#pragma once
#include "activity.h"
#include "week_view.h"
#include "month_view.h"
#include <string>

class App {
public:
    App();
    void render();

private:
    void renderBanner(ImDrawList* dl, ImVec2 pos, ImVec2 size);

    ActivityManager m_activityManager;
    WeekView m_weekView;
    MonthView m_monthView;

    enum ViewMode { VM_Week, VM_Month };
    ViewMode m_viewMode = VM_Week;

    std::string m_dataFilePath;
};
