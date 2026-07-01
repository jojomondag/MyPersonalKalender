#include "activity.h"
#include "theme.h"
#include "date_utils.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <random>
#include <sstream>
#include <iomanip>

using json = nlohmann::json;

std::string ActivityManager::generateId() {
    static std::mt19937 rng(std::random_device{}());
    static std::uniform_int_distribution<uint32_t> dist;
    std::ostringstream ss;
    ss << std::hex << std::setfill('0');
    ss << std::setw(8) << dist(rng) << "-";
    ss << std::setw(4) << (dist(rng) & 0xFFFF) << "-";
    ss << std::setw(4) << (dist(rng) & 0xFFFF) << "-";
    ss << std::setw(4) << (dist(rng) & 0xFFFF) << "-";
    ss << std::setw(8) << dist(rng) << std::setw(4) << (dist(rng) & 0xFFFF);
    return ss.str();
}

void ActivityManager::addActivity(const Activity& a) {
    Activity act = a;
    if (act.id.empty()) act.id = generateId();
    m_activities.push_back(act);
}

void ActivityManager::removeActivity(const std::string& id) {
    for (auto it = m_activities.begin(); it != m_activities.end(); ++it) {
        if (it->id == id) { m_activities.erase(it); return; }
    }
}

void ActivityManager::updateActivity(const Activity& a) {
    for (auto& act : m_activities) {
        if (act.id == a.id) { act = a; return; }
    }
}

std::vector<Activity> ActivityManager::activitiesForDate(Date d) const {
    int dow = d.dayOfWeek();
    std::vector<Activity> result;
    for (const auto& a : m_activities) {
        if (a.recurring) {
            if (a.dayOfWeek == dow) result.push_back(a);
        } else {
            if (a.date == d) result.push_back(a);
        }
    }
    return result;
}

void ActivityManager::saveToFile(const std::string& path) {
    json arr = json::array();
    for (const auto& a : m_activities) {
        json obj;
        obj["id"] = a.id;
        obj["title"] = a.title;
        obj["dayOfWeek"] = a.dayOfWeek;
        obj["date"] = a.date.format();
        obj["recurring"] = a.recurring;
        obj["startTime"] = Time(a.startMins).format();
        obj["endTime"] = Time(a.endMins).format();
        obj["color"] = DrawHelper::ColorToHex(a.color);
        arr.push_back(obj);
    }
    std::ofstream f(path);
    if (f.is_open()) f << arr.dump(2);
}

void ActivityManager::loadFromFile(const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open()) return;

    json arr;
    try { arr = json::parse(f); } catch (...) { return; }
    if (!arr.is_array()) return;

    m_activities.clear();
    for (const auto& obj : arr) {
        if (!obj.is_object()) continue;
        Activity a;
        a.id = obj.value("id", "");
        a.title = obj.value("title", "");
        a.dayOfWeek = obj.value("dayOfWeek", 0);
        a.startMins = Time::fromString(obj.value("startTime", "00:00")).mins;
        a.endMins = Time::fromString(obj.value("endTime", "01:00")).mins;
        a.color = DrawHelper::ColorFromHex(obj.value("color", "#e94560"));

        // New fields — old entries without "date" become recurring
        if (obj.contains("date")) {
            a.date = Date::fromString(obj.value("date", ""));
            a.recurring = obj.value("recurring", false);
        } else {
            a.recurring = true;
        }

        if (a.id.empty()) a.id = generateId();
        m_activities.push_back(a);
    }
}
