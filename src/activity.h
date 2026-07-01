#pragma once
#include <string>
#include <vector>
#include "imgui.h"
#include "date_utils.h"

struct Activity {
    std::string id;
    std::string title;
    int dayOfWeek = 0;          // 0=Mon..6=Sun (display column)
    Date date;                   // specific date (used when !recurring)
    bool recurring = false;      // true = repeat every week on dayOfWeek
    int startMins = 0;
    int endMins = 0;
    ImU32 color = IM_COL32(0xe9, 0x45, 0x60, 0xFF);
};

class ActivityManager {
public:
    void addActivity(const Activity& a);
    void removeActivity(const std::string& id);
    void updateActivity(const Activity& a);
    std::vector<Activity> activitiesForDate(Date d) const;
    const std::vector<Activity>& allActivities() const { return m_activities; }

    void saveToFile(const std::string& path);
    void loadFromFile(const std::string& path);

private:
    std::vector<Activity> m_activities;
    static std::string generateId();
};
