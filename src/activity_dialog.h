#pragma once
#include "activity.h"
#include <string>
#include <vector>

class ActivityDialog {
public:
    void openNew(int dayMin, int dayMax, int startMins, int endMins);
    void openEdit(const Activity& act);
    void render();

    bool wasAccepted() const { return m_accepted; }
    bool isDone() const { return m_done; }
    bool isRecurring() const { return m_recurring; }
    Activity getResult() const;
    std::vector<int> getSelectedDays() const;
    void reset();

private:
    bool m_wantOpen = false;
    bool m_accepted = false;
    bool m_done = false;
    bool m_isNew = true;
    bool m_recurring = false;

    char m_title[256] = {};
    bool m_days[7] = {};       // multi-day selection for new activities
    int m_dayOfWeek = 0;       // single-day selection for editing
    int m_startHour = 9, m_startMin = 0;
    int m_endHour = 10, m_endMin = 0;
    float m_color[3] = {0.914f, 0.271f, 0.376f};
    std::string m_id;
};
