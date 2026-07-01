#include "month_view.h"
#include "theme.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

MonthView::MonthView()
    : m_year(Date::today().year), m_month(Date::today().month)
{}

void MonthView::setMonth(int year, int month) {
    m_year = year; m_month = month;
}

void MonthView::goToNextMonth() {
    m_month++; if (m_month > 12) { m_month = 1; m_year++; }
}
void MonthView::goToPreviousMonth() {
    m_month--; if (m_month < 1) { m_month = 12; m_year--; }
}
void MonthView::goToCurrentMonth() {
    Date t = Date::today(); m_year = t.year; m_month = t.month;
}

int MonthView::numWeeks() const {
    Date first(m_year, m_month, 1);
    int startDow = first.dayOfWeek();
    int dim = first.daysInMonth();
    return (startDow + dim + 6) / 7;
}
int MonthView::gridCols() const { return numWeeks() <= 4 ? 2 : 3; }
int MonthView::gridRows() const { int c = gridCols(); return (numWeeks() + c - 1) / c; }

Date MonthView::firstWeekMonday() const {
    return Date(m_year, m_month, 1).mondayOfWeek();
}

// ── render ──────────────────────────────────────────────────────────────────
void MonthView::render(ImVec2 pos, ImVec2 size) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 mouse = io.MousePos;
    Date today = Date::today();
    static const char* dayN[] = {"Mon","Tue","Wed","Thu","Fri","Sat","Sun"};

    float hdrH = Theme::HEADER_HEIGHT;

    // Background
    dl->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y), Theme::Background);

    // Header
    dl->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + hdrH), Theme::Header);

    // Title
    {
        char title[64];
        snprintf(title, sizeof(title), "%s %d", Date(m_year, m_month, 1).monthName().c_str(), m_year);
        DrawHelper::TextCentered(dl,
            ImVec2(pos.x + 60, pos.y), ImVec2(pos.x + size.x - 60, pos.y + hdrH),
            Theme::Text, title, Fonts::large_);
    }

    // Nav arrows
    {
        float mid = pos.y + hdrH / 2;
        dl->AddRectFilled(ImVec2(pos.x+8, mid-15), ImVec2(pos.x+38, mid+15), Theme::White40, 6.0f);
        dl->AddTriangleFilled(
            ImVec2(pos.x+28, mid-8), ImVec2(pos.x+16, mid), ImVec2(pos.x+28, mid+8), Theme::Text);

        float rx = pos.x + size.x - 38;
        dl->AddRectFilled(ImVec2(rx, mid-15), ImVec2(rx+30, mid+15), Theme::White40, 6.0f);
        dl->AddTriangleFilled(
            ImVec2(rx+10, mid-8), ImVec2(rx+22, mid), ImVec2(rx+10, mid+8), Theme::Text);

        // Click
        if (ImGui::IsMouseClicked(0) && mouse.y >= pos.y && mouse.y < pos.y + hdrH) {
            if (mouse.x >= pos.x+8 && mouse.x <= pos.x+38 && mouse.y >= mid-15 && mouse.y <= mid+15)
                goToPreviousMonth();
            if (mouse.x >= rx && mouse.x <= rx+30 && mouse.y >= mid-15 && mouse.y <= mid+15)
                goToNextMonth();
        }
    }

    // Week boxes
    int weeks = numWeeks();
    int cols = gridCols();
    int rows = gridRows();
    float topPad = hdrH + Theme::BOX_MARGIN;
    float availW = size.x - 2 * Theme::BOX_MARGIN - (cols - 1) * Theme::BOX_GAP;
    float availH = size.y - (topPad - pos.y) - Theme::BOX_MARGIN - (rows - 1) * Theme::BOX_GAP;
    // Adjust: topPad is absolute, need relative
    float boxAreaTop = pos.y + topPad;
    availH = (pos.y + size.y) - boxAreaTop - Theme::BOX_MARGIN - (rows - 1) * Theme::BOX_GAP;
    float boxW = availW / cols;
    float boxH = availH / rows;

    Date weekMon = firstWeekMonday();

    for (int wi = 0; wi < weeks; ++wi) {
        int col = wi % cols;
        int row = wi / cols;
        float bx = pos.x + Theme::BOX_MARGIN + col * (boxW + Theme::BOX_GAP);
        float by = boxAreaTop + row * (boxH + Theme::BOX_GAP);
        ImVec2 bMin(bx, by), bMax(bx + boxW, by + boxH);
        Date sunday = weekMon.addDays(6);
        bool isCurrentWeek = (weekMon <= today && today <= sunday);

        // Shadow
        dl->AddRectFilled(ImVec2(bx+3, by+3), ImVec2(bx+boxW+3, by+boxH+3),
                          IM_COL32(0,0,0,50), 12.0f);
        // Box bg
        dl->AddRectFilled(bMin, bMax, Theme::Secondary, 12.0f);
        // Border
        dl->AddRect(bMin, bMax,
            isCurrentWeek ? Theme::Accent : Theme::BoxBorder,
            12.0f, 0, isCurrentWeek ? 2.0f : 1.0f);

        // Header strip
        dl->PushClipRect(bMin, ImVec2(bMax.x, by + Theme::BOX_HEADER_HEIGHT), true);
        dl->AddRectFilled(bMin, ImVec2(bMax.x, by + Theme::BOX_HEADER_HEIGHT + 12), Theme::Header, 12.0f);
        dl->PopClipRect();

        // Separator under header
        dl->AddLine(ImVec2(bx+1, by+Theme::BOX_HEADER_HEIGHT),
                    ImVec2(bx+boxW-1, by+Theme::BOX_HEADER_HEIGHT), Theme::GridFaint);

        // Week number
        {
            char wn[8]; snprintf(wn, sizeof(wn), "W%d", weekMon.weekNumber());
            dl->AddText(Fonts::small_, Fonts::small_ ? Fonts::small_->LegacySize : 13,
                ImVec2(bx + 10, by + (Theme::BOX_HEADER_HEIGHT - 13) / 2),
                isCurrentWeek ? Theme::Accent : Theme::DimText, wn);
        }

        // Day headers
        float dayW = boxW / 7.0f;
        for (int d = 0; d < 7; ++d) {
            Date dayDate = weekMon.addDays(d);
            bool inMonth = (dayDate.month == m_month && dayDate.year == m_year);
            bool isToday = (dayDate == today);
            float dx = bx + d * dayW;

            char label[16]; snprintf(label, sizeof(label), "%s %d", dayN[d], dayDate.day);
            ImU32 col = isToday ? Theme::Accent : (inMonth ? Theme::Text : Theme::DimText);
            DrawHelper::TextCentered(dl,
                ImVec2(dx, by), ImVec2(dx + dayW, by + Theme::BOX_HEADER_HEIGHT),
                col, label, Fonts::small_);
        }

        // Content area
        float contentTop = by + Theme::BOX_HEADER_HEIGHT;
        float contentH = boxH - Theme::BOX_HEADER_HEIGHT;
        double ppm = contentH / (24.0 * 60.0);

        // Vertical separators (dotted approx)
        for (int d = 1; d < 7; ++d) {
            float x = bx + d * dayW;
            for (float sy = contentTop + 2; sy < by + boxH - 2; sy += 6) {
                float sy2 = std::min(sy + 3.0f, by + boxH - 2);
                dl->AddLine(ImVec2(x, sy), ImVec2(x, sy2), Theme::GridFaint);
            }
        }

        // Today column highlight
        for (int d = 0; d < 7; ++d) {
            if (weekMon.addDays(d) == today) {
                float dx = bx + d * dayW;
                dl->PushClipRect(bMin, bMax, true);
                dl->AddRectFilled(ImVec2(dx, contentTop), ImVec2(dx + dayW, by + boxH),
                                  Theme::TodayBg);
                dl->PopClipRect();
                break;
            }
        }

        // Activities
        if (m_mgr) {
            dl->PushClipRect(bMin, bMax, true);
            for (int d = 0; d < 7; ++d) {
                Date dayDate = weekMon.addDays(d);
                if (dayDate.month != m_month || dayDate.year != m_year) continue;
                auto acts = m_mgr->activitiesForDate(dayDate);
                float dx = bx + d * dayW;
                for (const auto& act : acts) {
                    float y1 = contentTop + (float)(act.startMins * ppm);
                    float y2 = contentTop + (float)(act.endMins * ppm);
                    if (y2 - y1 < 3) y2 = y1 + 3;
                    dl->AddRectFilled(ImVec2(dx+2, y1), ImVec2(dx+dayW-2, y2),
                                      DrawHelper::WithAlpha(act.color, 180), 2.0f);
                }
            }
            dl->PopClipRect();
        }

        // Current time indicator
        if (isCurrentWeek) {
            int todayCol = today.dayOfWeek();
            Time now = Time::now();
            float y = contentTop + (float)(now.mins * ppm);
            float dx = bx + todayCol * dayW;
            dl->AddLine(ImVec2(dx+1, y), ImVec2(dx+dayW-1, y), Theme::Accent, 2.0f);
            dl->AddCircleFilled(ImVec2(dx+1, y), 3.0f, Theme::Accent);
        }

        // Click handling for this box
        if (ImGui::IsMouseClicked(0) && mouse.x >= bx && mouse.x < bx + boxW &&
            mouse.y >= contentTop && mouse.y < by + boxH) {
            int dayCol = std::clamp((int)((mouse.x - bx) / dayW), 0, 6);
            Date clickedDate = weekMon.addDays(dayCol);
            if (clickedDate.month == m_month && clickedDate.year == m_year) {
                m_dayClicked = true;
                m_clickedDate = clickedDate;
            }
        }

        weekMon = weekMon.addDays(7);
    }
}
