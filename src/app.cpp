#include "app.h"
#include "theme.h"
#include "date_utils.h"
#include <SDL.h>
#include <cstdio>
#include <ctime>

App::App() {
    // Data file path: next to executable
    char* basePath = SDL_GetBasePath();
    if (basePath) {
        m_dataFilePath = std::string(basePath) + "activities.json";
        SDL_free(basePath);
    } else {
        m_dataFilePath = "activities.json";
    }

    m_weekView.setActivityManager(&m_activityManager);
    m_monthView.setActivityManager(&m_activityManager);
    m_activityManager.loadFromFile(m_dataFilePath);
}

void App::render() {
    ImGuiIO& io = ImGui::GetIO();

    // Full-screen window
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImGui::ColorConvertU32ToFloat4(Theme::Background));

    ImGui::Begin("##main", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 winPos = ImGui::GetWindowPos();
    ImVec2 winSize = ImGui::GetWindowSize();

    // Banner
    ImVec2 bannerPos = winPos;
    ImVec2 bannerSize(winSize.x, Theme::BANNER_HEIGHT);
    renderBanner(dl, bannerPos, bannerSize);

    // View area
    ImVec2 viewPos(winPos.x, winPos.y + Theme::BANNER_HEIGHT);
    ImVec2 viewSize(winSize.x, winSize.y - Theme::BANNER_HEIGHT);

    if (m_viewMode == VM_Week) {
        m_weekView.render(viewPos, viewSize);
        if (m_weekView.dirty()) {
            m_activityManager.saveToFile(m_dataFilePath);
            m_weekView.clearDirty();
        }
    } else {
        m_monthView.render(viewPos, viewSize);
        if (m_monthView.dayWasClicked()) {
            m_weekView.goToWeek(m_monthView.clickedDay());
            m_monthView.clearClick();
            m_viewMode = VM_Week;
        }
    }

    ImGui::End();
    ImGui::PopStyleColor(1);
    ImGui::PopStyleVar(3);
}

void App::renderBanner(ImDrawList* dl, ImVec2 pos, ImVec2 size) {
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 mouse = io.MousePos;

    // Gradient background (left to right)
    ImVec2 tl = pos;
    ImVec2 br(pos.x + size.x, pos.y + size.y);
    dl->AddRectFilledMultiColor(tl, br, Theme::Header, Theme::HeaderGradEnd,
                                 Theme::HeaderGradEnd, Theme::Header);
    // Accent bottom border
    dl->AddLine(ImVec2(pos.x, br.y - 2), ImVec2(br.x, br.y - 2), Theme::Accent, 2.0f);

    Date today = Date::today();
    Time now = Time::now();

    // Three regions: left (week), center (time), right (date)
    float third = size.x / 3.0f;
    ImVec2 leftMin(pos.x + 30, pos.y);
    ImVec2 leftMax(pos.x + third, pos.y + size.y);
    ImVec2 centerMin(pos.x + third, pos.y);
    ImVec2 centerMax(pos.x + 2 * third, pos.y + size.y);
    ImVec2 rightMin(pos.x + 2 * third, pos.y);
    ImVec2 rightMax(pos.x + size.x - 30, pos.y + size.y);

    if (m_viewMode == VM_Week) {
        // Week number
        Date ws = m_weekView.weekStart();
        char weekLabel[32]; snprintf(weekLabel, sizeof(weekLabel), "Week %d", ws.weekNumber());
        DrawHelper::TextLeft(dl, leftMin, leftMax, Theme::Text, weekLabel, Fonts::large_);

        // Date label (clickable)
        Date dispSun = ws.addDays(6);
        char dateLabel[64];
        if (ws.month != dispSun.month) {
            snprintf(dateLabel, sizeof(dateLabel), "%s / %s %d",
                     ws.shortMonthName().c_str(), dispSun.shortMonthName().c_str(), dispSun.year);
        } else {
            snprintf(dateLabel, sizeof(dateLabel), "%s %d",
                     ws.monthName().c_str(), ws.year);
        }
        // Hover highlight
        bool dateHover = (mouse.x >= rightMin.x && mouse.x <= rightMax.x &&
                          mouse.y >= rightMin.y && mouse.y <= rightMax.y);
        ImU32 dateCol = dateHover ? Theme::Accent : Theme::Text;
        DrawHelper::TextRight(dl, rightMin, rightMax, dateCol, dateLabel, Fonts::large_);
        if (dateHover) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        if (dateHover && ImGui::IsMouseClicked(0)) {
            Date thu = ws.addDays(3);
            m_monthView.setMonth(thu.year, thu.month);
            m_viewMode = VM_Month;
        }
    } else {
        // Month view banner
        char yearLabel[16]; snprintf(yearLabel, sizeof(yearLabel), "%d", m_monthView.displayedYear());
        DrawHelper::TextLeft(dl, leftMin, leftMax, Theme::Text, yearLabel, Fonts::large_);

        char monthLabel[64]; snprintf(monthLabel, sizeof(monthLabel), "%s %d",
            Date(m_monthView.displayedYear(), m_monthView.displayedMonth(), 1).monthName().c_str(),
            m_monthView.displayedYear());
        bool dateHover = (mouse.x >= rightMin.x && mouse.x <= rightMax.x &&
                          mouse.y >= rightMin.y && mouse.y <= rightMax.y);
        ImU32 dateCol = dateHover ? Theme::Accent : Theme::Text;
        DrawHelper::TextRight(dl, rightMin, rightMax, dateCol, monthLabel, Fonts::large_);
        if (dateHover) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        if (dateHover && ImGui::IsMouseClicked(0)) m_viewMode = VM_Week;
    }

    // Center: live time (clickable → go to current week)
    {
        // Get current time with seconds
        time_t t = time(nullptr);
        struct tm lt;
#ifdef _WIN32
        localtime_s(&lt, &t);
#else
        localtime_r(&t, &lt);
#endif
        char timeStr[64];
        // Format: "Monday  09:45:23 AM"
        const char* ampm = lt.tm_hour >= 12 ? "PM" : "AM";
        int h12 = lt.tm_hour % 12; if (h12 == 0) h12 = 12;
        snprintf(timeStr, sizeof(timeStr), "%s  %02d:%02d:%02d %s",
                 today.fullDayName().c_str(), h12, lt.tm_min, lt.tm_sec, ampm);

        bool timeHover = (mouse.x >= centerMin.x && mouse.x <= centerMax.x &&
                          mouse.y >= centerMin.y && mouse.y <= centerMax.y);
        ImU32 timeCol = timeHover ? Theme::Accent : Theme::White;
        DrawHelper::TextCentered(dl, centerMin, centerMax, timeCol, timeStr, Fonts::huge_);
        if (timeHover) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        if (timeHover && ImGui::IsMouseClicked(0)) {
            if (m_viewMode == VM_Month) m_viewMode = VM_Week;
            m_weekView.goToCurrentWeek();
        }
    }
}
