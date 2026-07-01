#pragma once
#include "activity.h"
#include "date_utils.h"

class MonthView {
public:
    MonthView();

    void setActivityManager(ActivityManager* mgr) { m_mgr = mgr; }
    void setMonth(int year, int month);
    void render(ImVec2 pos, ImVec2 size);

    int displayedYear() const { return m_year; }
    int displayedMonth() const { return m_month; }

    void goToNextMonth();
    void goToPreviousMonth();
    void goToCurrentMonth();

    bool dayWasClicked() const { return m_dayClicked; }
    Date clickedDay() const { return m_clickedDate; }
    void clearClick() { m_dayClicked = false; }

private:
    int numWeeks() const;
    int gridCols() const;
    int gridRows() const;
    Date firstWeekMonday() const;

    int m_year, m_month;
    ActivityManager* m_mgr = nullptr;
    bool m_dayClicked = false;
    Date m_clickedDate;
};
