#include "week_view.h"
#include "theme.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

WeekView::WeekView()
    : m_weekStart(Date::today().mondayOfWeek())
{}

void WeekView::goToNextWeek()     { m_weekStart = m_weekStart.addDays(7); }
void WeekView::goToPreviousWeek() { m_weekStart = m_weekStart.addDays(-7); }
void WeekView::goToCurrentWeek()  { m_weekStart = Date::today().mondayOfWeek(); }
void WeekView::goToWeek(Date d)   { m_weekStart = d.mondayOfWeek(); }

// ── helpers ─────────────────────────────────────────────────────────────────
struct Layout {
    ImVec2 pos, size;
    float colW, calTop, calBot, ppm, gutterW, hdrH;

    float xForDay(int d) const { return pos.x + gutterW + d * colW; }
    float yForTime(int mins) const { return calTop + mins * ppm; }
    int dayAtX(float x) const { return std::clamp((int)((x - pos.x - gutterW) / colW), 0, 6); }
    int minsAtY(float y) const { return std::clamp((int)((y - calTop) / ppm), 0, 24 * 60 - 1); }
    static int snap(int m) { int s = ((m+15)/30)*30; return std::min(s, 23*60+30); }

    ImVec2 actMin(int day, int startMins) const {
        return ImVec2(xForDay(day) + 2, yForTime(startMins));
    }
    ImVec2 actMax(int day, int startMins, int endMins) const {
        float y2 = yForTime(endMins);
        float y1 = yForTime(startMins);
        if (y2 - y1 < 18) y2 = y1 + 18;
        return ImVec2(xForDay(day) + colW - 2, y2);
    }
};

static Layout makeLayout(ImVec2 pos, ImVec2 size) {
    Layout L;
    L.pos = pos; L.size = size;
    L.hdrH = Theme::HEADER_HEIGHT;
    L.gutterW = Theme::TIME_GUTTER_WIDTH;
    L.colW = (size.x - L.gutterW) / 7.0f;
    L.calTop = pos.y + L.hdrH;
    L.calBot = pos.y + size.y;
    L.ppm = (L.calBot - L.calTop) / (24.0f * 60.0f);
    return L;
}

enum HitEdge { NoEdge, TopEdge, BottomEdge, LeftEdge, RightEdge };

static HitEdge edgeTest(const Layout& L, ImVec2 mouse, ActivityManager* mgr,
                        Date weekStart, Activity* outAct, int edgeZone) {
    if (!mgr || mouse.y < L.calTop || mouse.x < L.pos.x + L.gutterW) return NoEdge;
    int primaryDay = L.dayAtX(mouse.x);
    for (int d = std::max(0, primaryDay - 1); d <= std::min(6, primaryDay + 1); ++d) {
        auto acts = mgr->activitiesForDate(weekStart.addDays(d));
        for (const auto& a : acts) {
            ImVec2 rMin = L.actMin(d, a.startMins);
            ImVec2 rMax = L.actMax(d, a.startMins, a.endMins);
            if (mouse.x < rMin.x - edgeZone || mouse.x > rMax.x + edgeZone ||
                mouse.y < rMin.y - edgeZone || mouse.y > rMax.y + edgeZone) continue;

            bool inX = (mouse.x >= rMin.x - 2 && mouse.x <= rMax.x + 2);
            bool inYMid = (mouse.y >= rMin.y + edgeZone && mouse.y <= rMax.y - edgeZone);

            if (inX && std::abs(mouse.y - rMin.y) <= edgeZone) { if(outAct) {*outAct=a; outAct->dayOfWeek=d;} return TopEdge; }
            if (inX && std::abs(mouse.y - rMax.y) <= edgeZone) { if(outAct) {*outAct=a; outAct->dayOfWeek=d;} return BottomEdge; }
            if (inYMid && std::abs(mouse.x - rMin.x) <= edgeZone) { if(outAct) {*outAct=a; outAct->dayOfWeek=d;} return LeftEdge; }
            if (inYMid && std::abs(mouse.x - rMax.x) <= edgeZone) { if(outAct) {*outAct=a; outAct->dayOfWeek=d;} return RightEdge; }
        }
    }
    return NoEdge;
}

static Activity* hitTest(const Layout& L, ImVec2 mouse, ActivityManager* mgr, Date weekStart) {
    if (!mgr || mouse.y < L.calTop || mouse.x < L.pos.x + L.gutterW) return nullptr;
    int day = L.dayAtX(mouse.x);
    static Activity found;
    auto acts = mgr->activitiesForDate(weekStart.addDays(day));
    for (const auto& a : acts) {
        ImVec2 rMin = L.actMin(day, a.startMins);
        ImVec2 rMax = L.actMax(day, a.startMins, a.endMins);
        if (mouse.x >= rMin.x && mouse.x <= rMax.x && mouse.y >= rMin.y && mouse.y <= rMax.y) {
            found = a;
            found.dayOfWeek = day;  // ensure column matches for display
            return &found;
        }
    }
    return nullptr;
}

// ── render ──────────────────────────────────────────────────────────────────
void WeekView::render(ImVec2 pos, ImVec2 size) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 mouse = io.MousePos;
    Layout L = makeLayout(pos, size);
    Date today = Date::today();
    static const char* dayN[] = {"Mon","Tue","Wed","Thu","Fri","Sat","Sun"};

    bool mouseInCal = (mouse.x >= pos.x + L.gutterW && mouse.y >= L.calTop &&
                       mouse.x < pos.x + size.x && mouse.y < L.calBot);
    bool mouseInHdr = (mouse.y >= pos.y && mouse.y < L.calTop &&
                       mouse.x >= pos.x && mouse.x < pos.x + size.x);

    // ── Handle dialog result ────────────────────────────────────────────
    if (m_dialog.isDone()) {
        if (m_dialog.wasAccepted() && m_mgr) {
            Activity result = m_dialog.getResult();
            if (m_editPending) {
                result.id = m_editAct.id;
                result.date = m_editAct.date;
                if (!result.recurring) {
                    // Update date to match the (possibly changed) dayOfWeek
                    result.date = m_weekStart.addDays(result.dayOfWeek);
                }
                m_mgr->updateActivity(result);
            } else {
                for (int d : m_dialog.getSelectedDays()) {
                    Activity copy = result;
                    copy.dayOfWeek = d;
                    copy.date = m_weekStart.addDays(d);
                    copy.id.clear();
                    m_mgr->addActivity(copy);
                }
            }
            m_dirty = true;
        }
        m_dialog.reset();
        m_dialogPending = false;
        m_editPending = false;
    }

    // ── INPUT: mouse press ──────────────────────────────────────────────
    if (ImGui::IsMouseClicked(0) && !m_dialogPending && !m_editPending) {
        // Nav arrows
        if (mouseInHdr) {
            ImVec2 leftR(pos.x + 8, pos.y + L.hdrH / 2 - 15);
            if (mouse.x >= leftR.x && mouse.x <= leftR.x + 30 &&
                mouse.y >= leftR.y && mouse.y <= leftR.y + 30) {
                goToPreviousWeek();
            }
            float rightX = L.xForDay(7) - 38;
            if (mouse.x >= rightX && mouse.x <= rightX + 30 &&
                mouse.y >= pos.y + L.hdrH/2 - 15 && mouse.y <= pos.y + L.hdrH/2 + 15) {
                goToNextWeek();
            }
        }

        if (mouseInCal) {
            bool shift = io.KeyShift;
            bool ctrl = io.KeyCtrl;

            // Edge resize
            Activity edgeAct;
            HitEdge edge = edgeTest(L, mouse, m_mgr, m_weekStart, &edgeAct, Theme::EDGE_ZONE);
            if (edge != NoEdge) {
                bool isH = (edge == LeftEdge || edge == RightEdge);
                if (isH && m_selectedIds.size() > 1) {
                    // fall through to move
                } else {
                    m_resizingAct = edgeAct;
                    m_resizeTargetDay = edgeAct.dayOfWeek;
                    m_resizeTargetStartMins = edgeAct.startMins;
                    m_resizeTargetEndMins = edgeAct.endMins;
                    switch (edge) {
                        case TopEdge:    m_dragMode = DM_ResizeTop; break;
                        case BottomEdge: m_dragMode = DM_ResizeBottom; break;
                        case LeftEdge:   m_dragMode = DM_ResizeLeft; break;
                        case RightEdge:  m_dragMode = DM_ResizeRight; break;
                        default: break;
                    }
                    goto input_done;
                }
            }

            // Hit activity
            Activity* hit = hitTest(L, mouse, m_mgr, m_weekStart);
            if (hit) {
                if (ctrl) {
                    if (m_selectedIds.count(hit->id)) m_selectedIds.erase(hit->id);
                    else m_selectedIds.insert(hit->id);
                    goto input_done;
                }
                if (shift) { m_selectedIds.insert(hit->id); goto input_done; }

                if (!m_selectedIds.count(hit->id)) {
                    m_selectedIds.clear();
                    m_selectedIds.insert(hit->id);
                }

                // Start multi-move
                m_dragMode = DM_Moving;
                m_moveSnaps.clear();
                for (const auto& a : m_mgr->allActivities()) {
                    if (m_selectedIds.count(a.id)) {
                        MoveSnapshot snap;
                        snap.act = a;
                        snap.targetDay = a.dayOfWeek;
                        snap.targetStartMins = a.startMins;
                        snap.targetEndMins = a.endMins;
                        m_moveSnaps.push_back(snap);
                    }
                }
                m_moveAnchorOrigDay = hit->dayOfWeek;
                m_moveAnchorOrigMins = hit->startMins;
                m_moveClickOffsetMins = L.minsAtY(mouse.y) - hit->startMins;
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                goto input_done;
            }

            // Empty space: create
            if (!shift && !ctrl) m_selectedIds.clear();
            m_dragMode = DM_Creating;
            m_dragStartDay = L.dayAtX(mouse.x);
            m_dragEndDay = m_dragStartDay;
            m_dragStartMins = Layout::snap(L.minsAtY(mouse.y));
            m_dragEndMins = m_dragStartMins;
        }
    }
    input_done:

    // ── INPUT: right-click context menu ─────────────────────────────────
    if (ImGui::IsMouseClicked(1) && mouseInCal && m_dragMode == DM_None) {
        m_contextDay = L.dayAtX(mouse.x);
        m_contextMins = L.minsAtY(mouse.y);
        Activity* hit = hitTest(L, mouse, m_mgr, m_weekStart);
        m_contextHasAct = (hit != nullptr);
        if (hit) m_contextAct = *hit;
        ImGui::OpenPopup("##weekctx");
    }

    // ── INPUT: mouse drag ───────────────────────────────────────────────
    if (ImGui::IsMouseDown(0)) {
        if (m_dragMode == DM_Moving) {
            int curDay = L.dayAtX(mouse.x);
            int curMins = L.minsAtY(mouse.y) - m_moveClickOffsetMins;
            int snapped = Layout::snap(curMins);
            int dayDelta = curDay - m_moveAnchorOrigDay;
            int minsDelta = snapped - m_moveAnchorOrigMins;
            for (auto& snap : m_moveSnaps) {
                int dur = snap.act.endMins - snap.act.startMins;
                int nd = std::clamp(snap.act.dayOfWeek + dayDelta, 0, 6);
                int ns = snap.act.startMins + minsDelta;
                if (ns < 0) ns = 0;
                if (ns + dur > 24*60) ns = 24*60 - dur;
                snap.targetDay = nd;
                snap.targetStartMins = ns;
                snap.targetEndMins = ns + dur;
            }
        }
        if (m_dragMode == DM_ResizeTop) {
            int snapped = Layout::snap(L.minsAtY(mouse.y));
            if (snapped >= m_resizingAct.endMins) snapped = m_resizingAct.endMins - 30;
            if (snapped < 0) snapped = 0;
            m_resizeTargetStartMins = snapped;
            m_resizeTargetEndMins = m_resizingAct.endMins;
        }
        if (m_dragMode == DM_ResizeBottom) {
            int snapped = Layout::snap(L.minsAtY(mouse.y));
            if (snapped <= m_resizingAct.startMins) snapped = m_resizingAct.startMins + 30;
            if (snapped > 24*60) snapped = 24*60;
            m_resizeTargetStartMins = m_resizingAct.startMins;
            m_resizeTargetEndMins = snapped;
        }
        if (m_dragMode == DM_ResizeLeft || m_dragMode == DM_ResizeRight) {
            m_resizeTargetDay = std::clamp(L.dayAtX(mouse.x), 0, 6);
            m_resizeTargetStartMins = m_resizingAct.startMins;
            m_resizeTargetEndMins = m_resizingAct.endMins;
        }
        if (m_dragMode == DM_Creating) {
            m_dragEndDay = L.dayAtX(mouse.x);
            m_dragEndMins = Layout::snap(L.minsAtY(mouse.y));
        }
    }

    // ── INPUT: mouse release ────────────────────────────────────────────
    if (ImGui::IsMouseReleased(0)) {
        if (m_dragMode == DM_Moving && m_mgr) {
            for (const auto& snap : m_moveSnaps) {
                Activity up = snap.act;
                up.dayOfWeek = snap.targetDay;
                up.startMins = snap.targetStartMins;
                up.endMins = snap.targetEndMins;
                if (!up.recurring)
                    up.date = m_weekStart.addDays(snap.targetDay);
                m_mgr->updateActivity(up);
            }
            m_dirty = true;
            m_moveSnaps.clear();
        }
        if ((m_dragMode == DM_ResizeTop || m_dragMode == DM_ResizeBottom) && m_mgr) {
            Activity up = m_resizingAct;
            up.startMins = m_resizeTargetStartMins;
            up.endMins = m_resizeTargetEndMins;
            m_mgr->updateActivity(up);
            m_dirty = true;
        }
        if ((m_dragMode == DM_ResizeLeft || m_dragMode == DM_ResizeRight) && m_mgr) {
            int dMin = std::min(m_resizingAct.dayOfWeek, m_resizeTargetDay);
            int dMax = std::max(m_resizingAct.dayOfWeek, m_resizeTargetDay);
            for (int d = dMin; d <= dMax; ++d) {
                if (d == m_resizingAct.dayOfWeek) continue;
                Activity copy = m_resizingAct;
                copy.id.clear();
                copy.dayOfWeek = d;
                if (!copy.recurring)
                    copy.date = m_weekStart.addDays(d);
                m_mgr->addActivity(copy);
            }
            m_dirty = true;
        }
        if (m_dragMode == DM_Creating) {
            m_dragEndDay = L.dayAtX(mouse.x);
            m_dragEndMins = Layout::snap(L.minsAtY(mouse.y));
            if (m_dragStartMins != m_dragEndMins && m_mgr) {
                int dMin = std::min(m_dragStartDay, m_dragEndDay);
                int dMax = std::max(m_dragStartDay, m_dragEndDay);
                int tMin = std::min(m_dragStartMins, m_dragEndMins);
                int tMax = std::max(m_dragStartMins, m_dragEndMins);
                m_dialogPending = true;
                m_dialog.openNew(dMin, dMax, tMin, tMax);
            }
        }
        if (m_dragMode != DM_None) m_dragMode = DM_None;
    }

    // ── Hover cursor ────────────────────────────────────────────────────
    if (m_dragMode == DM_None && mouseInCal && !m_dialogPending && !m_editPending) {
        Activity ea;
        HitEdge he = edgeTest(L, mouse, m_mgr, m_weekStart, &ea, Theme::EDGE_ZONE);
        switch (he) {
            case TopEdge: case BottomEdge:
                ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS); break;
            case LeftEdge: case RightEdge:
                ImGui::SetMouseCursor(m_selectedIds.size() > 1 ?
                    ImGuiMouseCursor_Hand : ImGuiMouseCursor_ResizeEW); break;
            default: {
                Activity* h = hitTest(L, mouse, m_mgr, m_weekStart);
                ImGui::SetMouseCursor(h ? ImGuiMouseCursor_Hand : ImGuiMouseCursor_Arrow);
            } break;
        }
    }

    // ═══════════════════════════════════════════════════════════════════════
    // DRAWING
    // ═══════════════════════════════════════════════════════════════════════

    // Background
    dl->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y), Theme::Secondary);

    // Header background
    dl->AddRectFilled(pos, ImVec2(pos.x + size.x, L.calTop), Theme::Header);

    // Day column headers
    for (int i = 0; i < 7; ++i) {
        Date dayDate = m_weekStart.addDays(i);
        float x = L.xForDay(i);
        if (dayDate == today)
            dl->AddRectFilled(ImVec2(x, pos.y), ImVec2(x + L.colW, L.calTop), Theme::Accent);

        char label[32];
        snprintf(label, sizeof(label), "%s %d", dayN[i], dayDate.day);
        DrawHelper::TextCentered(dl,
            ImVec2(x, pos.y), ImVec2(x + L.colW, L.calTop),
            Theme::Text, label, Fonts::normal_);
    }

    // Nav arrows
    {
        float hdrMid = pos.y + L.hdrH / 2;
        // Left
        dl->AddRectFilled(ImVec2(pos.x+8, hdrMid-15), ImVec2(pos.x+38, hdrMid+15),
                          Theme::White40, 6.0f);
        dl->AddTriangleFilled(
            ImVec2(pos.x+28, hdrMid-8), ImVec2(pos.x+16, hdrMid), ImVec2(pos.x+28, hdrMid+8),
            Theme::Text);
        // Right
        float rx = L.xForDay(7) - 38;
        dl->AddRectFilled(ImVec2(rx, hdrMid-15), ImVec2(rx+30, hdrMid+15),
                          Theme::White40, 6.0f);
        dl->AddTriangleFilled(
            ImVec2(rx+10, hdrMid-8), ImVec2(rx+22, hdrMid), ImVec2(rx+10, hdrMid+8),
            Theme::Text);
    }

    // Time gutter
    for (int h = 0; h < 24; ++h) {
        float y = L.yForTime(h * 60);
        char buf[8]; snprintf(buf, sizeof(buf), "%02d:00", h);
        DrawHelper::TextRight(dl,
            ImVec2(pos.x, y + 2), ImVec2(pos.x + L.gutterW - 6, y + 18),
            Theme::Text, buf, Fonts::small_);
    }

    // Hour grid lines
    for (int h = 0; h < 24; ++h) {
        float y = L.yForTime(h * 60);
        dl->AddLine(ImVec2(pos.x + L.gutterW, y), ImVec2(pos.x + size.x, y), Theme::Grid);
    }

    // Vertical day separators
    for (int i = 0; i <= 7; ++i) {
        float x = L.xForDay(i);
        dl->AddLine(ImVec2(x, L.calTop), ImVec2(x, L.calBot), Theme::Grid);
    }

    // Month boundary
    for (int i = 0; i < 6; ++i) {
        Date d1 = m_weekStart.addDays(i);
        Date d2 = m_weekStart.addDays(i + 1);
        if (d1.month != d2.month) {
            float x = L.xForDay(i + 1);
            for (float y = pos.y; y < L.calBot; y += 10) {
                float y2 = std::min(y + 6, L.calBot);
                dl->AddLine(ImVec2(x, y), ImVec2(x, y2), Theme::Accent, 2.0f);
            }
            break;
        }
    }

    // Drag-to-create overlay
    if (m_dragMode == DM_Creating) {
        int dMin = std::min(m_dragStartDay, m_dragEndDay);
        int dMax = std::max(m_dragStartDay, m_dragEndDay);
        int tMin = std::min(m_dragStartMins, m_dragEndMins);
        int tMax = std::max(m_dragStartMins, m_dragEndMins);
        for (int d = dMin; d <= dMax; ++d) {
            ImVec2 rMin(L.xForDay(d) + 1, L.yForTime(tMin));
            ImVec2 rMax(L.xForDay(d) + L.colW - 1, L.yForTime(tMax));
            dl->AddRectFilled(rMin, rMax, Theme::AccentDim, 4.0f);
            dl->AddRect(rMin, rMax, Theme::Accent, 4.0f, 0, 2.0f);
        }
        char tLabel[16];
        snprintf(tLabel, sizeof(tLabel), "%02d:%02d - %02d:%02d",
                 tMin/60, tMin%60, tMax/60, tMax%60);
        dl->AddText(Fonts::small_, Fonts::small_ ? Fonts::small_->LegacySize : 13,
            ImVec2(L.xForDay(dMin) + 6, L.yForTime(tMin) + 2), Theme::Accent, tLabel);
    }

    // Build ghost set (activities being moved/resized)
    std::set<std::string> ghostIds;
    if (m_dragMode == DM_Moving)
        for (const auto& s : m_moveSnaps) ghostIds.insert(s.act.id);
    bool isResizing = (m_dragMode >= DM_ResizeTop && m_dragMode <= DM_ResizeRight);
    if (isResizing) ghostIds.insert(m_resizingAct.id);

    // Activities
    if (m_mgr) {
        for (int day = 0; day < 7; ++day) {
            auto acts = m_mgr->activitiesForDate(m_weekStart.addDays(day));
            for (const auto& act : acts) {
                bool isGhost = ghostIds.count(act.id) > 0;
                bool isSel = m_selectedIds.count(act.id) > 0;
                ImVec2 rMin = L.actMin(day, act.startMins);
                ImVec2 rMax = L.actMax(day, act.startMins, act.endMins);

                if (isGhost) {
                    dl->AddRectFilled(rMin, rMax, DrawHelper::WithAlpha(act.color, 50), 5.0f);
                } else {
                    dl->AddRectFilled(rMin, rMax, DrawHelper::WithAlpha(act.color, 180), 5.0f);
                    // Title text (clipped)
                    dl->PushClipRect(ImVec2(rMin.x+4, rMin.y+2), ImVec2(rMax.x-4, rMax.y-2), true);
                    dl->AddText(Fonts::small_, Fonts::small_ ? Fonts::small_->LegacySize : 13,
                        ImVec2(rMin.x + 4, rMin.y + 2), Theme::Text, act.title.c_str());
                    dl->PopClipRect();

                    if (isSel) {
                        dl->AddRect(ImVec2(rMin.x-1, rMin.y-1), ImVec2(rMax.x+1, rMax.y+1),
                                    Theme::Accent, 5.0f, 0, 2.0f);
                        float cx = (rMin.x + rMax.x) / 2, cy = (rMin.y + rMax.y) / 2;
                        dl->AddRectFilled(ImVec2(cx-12, rMin.y-3), ImVec2(cx+12, rMin.y+2), Theme::Accent, 2.0f);
                        dl->AddRectFilled(ImVec2(cx-12, rMax.y-2), ImVec2(cx+12, rMax.y+3), Theme::Accent, 2.0f);
                        dl->AddRectFilled(ImVec2(rMin.x-3, cy-12), ImVec2(rMin.x+2, cy+12), Theme::Accent, 2.0f);
                        dl->AddRectFilled(ImVec2(rMax.x-2, cy-12), ImVec2(rMax.x+3, cy+12), Theme::Accent, 2.0f);
                    }
                }
            }
        }
    }

    // Move previews
    if (m_dragMode == DM_Moving) {
        for (const auto& snap : m_moveSnaps) {
            ImVec2 rMin = L.actMin(snap.targetDay, snap.targetStartMins);
            ImVec2 rMax = L.actMax(snap.targetDay, snap.targetStartMins, snap.targetEndMins);
            dl->AddRectFilled(ImVec2(rMin.x+3, rMin.y+3), ImVec2(rMax.x+3, rMax.y+3),
                              Theme::ShadowDark, 5.0f);
            dl->AddRectFilled(rMin, rMax, DrawHelper::WithAlpha(snap.act.color, 220), 5.0f);
            dl->AddRect(rMin, rMax, Theme::Accent, 5.0f, 0, 2.0f);
            dl->PushClipRect(ImVec2(rMin.x+4, rMin.y+2), ImVec2(rMax.x-4, rMax.y-2), true);
            dl->AddText(Fonts::small_, Fonts::small_ ? Fonts::small_->LegacySize : 13,
                ImVec2(rMin.x+4, rMin.y+2), Theme::Text, snap.act.title.c_str());
            dl->PopClipRect();
            char tl[16]; snprintf(tl, sizeof(tl), "%02d:%02d - %02d:%02d",
                snap.targetStartMins/60, snap.targetStartMins%60,
                snap.targetEndMins/60, snap.targetEndMins%60);
            DrawHelper::TextCentered(dl,
                ImVec2(rMin.x, rMax.y+2), ImVec2(rMax.x, rMax.y+16),
                Theme::Accent, tl, Fonts::small_);
        }
    }

    // Resize preview
    if (isResizing) {
        bool isH = (m_dragMode == DM_ResizeLeft || m_dragMode == DM_ResizeRight);
        int dMin, dMax;
        if (isH) { dMin = std::min(m_resizingAct.dayOfWeek, m_resizeTargetDay);
                    dMax = std::max(m_resizingAct.dayOfWeek, m_resizeTargetDay); }
        else { dMin = dMax = m_resizingAct.dayOfWeek; }

        for (int d = dMin; d <= dMax; ++d) {
            ImVec2 rMin = L.actMin(d, m_resizeTargetStartMins);
            ImVec2 rMax = L.actMax(d, m_resizeTargetStartMins, m_resizeTargetEndMins);
            dl->AddRectFilled(ImVec2(rMin.x+3, rMin.y+3), ImVec2(rMax.x+3, rMax.y+3),
                              Theme::ShadowDark, 5.0f);
            dl->AddRectFilled(rMin, rMax, DrawHelper::WithAlpha(m_resizingAct.color, 220), 5.0f);
            dl->AddRect(rMin, rMax, Theme::Accent, 5.0f, 0, 2.0f);
            dl->PushClipRect(ImVec2(rMin.x+4, rMin.y+2), ImVec2(rMax.x-4, rMax.y-2), true);
            dl->AddText(Fonts::small_, Fonts::small_ ? Fonts::small_->LegacySize : 13,
                ImVec2(rMin.x+4, rMin.y+2), Theme::Text, m_resizingAct.title.c_str());
            dl->PopClipRect();
        }
        char tl[16]; snprintf(tl, sizeof(tl), "%02d:%02d - %02d:%02d",
            m_resizeTargetStartMins/60, m_resizeTargetStartMins%60,
            m_resizeTargetEndMins/60, m_resizeTargetEndMins%60);
        DrawHelper::TextCentered(dl,
            ImVec2(L.xForDay(dMin)+2, L.yForTime(m_resizeTargetEndMins)+2),
            ImVec2(L.xForDay(dMin)+L.colW-2, L.yForTime(m_resizeTargetEndMins)+16),
            Theme::Accent, tl, Fonts::small_);
    }

    // Current time indicator
    bool isCurrentWeek = (m_weekStart == today.mondayOfWeek());
    if (isCurrentWeek) {
        int todayIdx = today.dayOfWeek();
        Time now = Time::now();
        float y = L.yForTime(now.mins);
        float x = L.xForDay(todayIdx);
        dl->AddLine(ImVec2(x, y), ImVec2(x + L.colW, y), Theme::Accent, 2.0f);
        dl->AddCircleFilled(ImVec2(x, y), 5.0f, Theme::Accent);
    }

    // ── Context menu popup ──────────────────────────────────────────────
    ImGui::PushStyleColor(ImGuiCol_PopupBg, ImGui::ColorConvertU32ToFloat4(Theme::Secondary));
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(Theme::Text));
    if (ImGui::BeginPopup("##weekctx")) {
        if (ImGui::MenuItem("Add Activity...")) {
            int tStart = (m_contextMins / 60) * 60;
            int tEnd = std::min(tStart + 60, 24 * 60);
            m_dialogPending = true;
            m_editPending = false;
            m_dialog.openNew(m_contextDay, m_contextDay, tStart, tEnd);
        }
        if (m_contextHasAct) {
            char editLabel[128]; snprintf(editLabel, sizeof(editLabel), "Edit \"%s\"...", m_contextAct.title.c_str());
            if (ImGui::MenuItem(editLabel)) {
                m_editPending = true;
                m_editAct = m_contextAct;
                m_dialog.openEdit(m_contextAct);
            }
            char delLabel[128]; snprintf(delLabel, sizeof(delLabel), "Delete \"%s\"", m_contextAct.title.c_str());
            if (ImGui::MenuItem(delLabel)) {
                if (m_mgr) {
                    m_mgr->removeActivity(m_contextAct.id);
                    m_selectedIds.erase(m_contextAct.id);
                    m_dirty = true;
                }
            }
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleColor(2);

    // Activity dialog
    m_dialog.render();
}
