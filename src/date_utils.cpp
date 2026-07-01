#include "date_utils.h"
#include <ctime>
#include <cstdio>
#include <algorithm>

static int days_from_civil(int y, unsigned m, unsigned d) {
    y -= (m <= 2);
    const int era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<int>(doe) - 719468;
}

static void civil_from_days(int z, int& y, unsigned& m, unsigned& d) {
    z += 719468;
    const int era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = static_cast<unsigned>(z - era * 146097);
    const unsigned yoe = (doe - doe / 1461 + doe / 36524 - doe / 146096) / 365;
    y = static_cast<int>(yoe) + era * 400;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    d = doy - (153 * mp + 2) / 5 + 1;
    m = mp < 10 ? mp + 3 : mp - 9;
    y += (m <= 2);
}

static unsigned weekday_from_days(int z) {
    return static_cast<unsigned>(z >= -4 ? (z + 4) % 7 : (z + 5) % 7 + 6);
}

static const char* g_monthNames[] = {
    "January","February","March","April","May","June",
    "July","August","September","October","November","December"
};
static const char* g_shortMonthNames[] = {
    "Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"
};
static const char* g_shortDayNames[] = {"Mon","Tue","Wed","Thu","Fri","Sat","Sun"};
static const char* g_fullDayNames[] = {
    "Monday","Tuesday","Wednesday","Thursday","Friday","Saturday","Sunday"
};

bool Date::operator<(const Date& o) const {
    if (year != o.year) return year < o.year;
    if (month != o.month) return month < o.month;
    return day < o.day;
}

int Date::toDays() const {
    return days_from_civil(year, (unsigned)month, (unsigned)day);
}

Date Date::fromDays(int days) {
    int y; unsigned m, d;
    civil_from_days(days, y, m, d);
    return Date(y, (int)m, (int)d);
}

int Date::dayOfWeek() const {
    unsigned w = weekday_from_days(toDays());
    return (int)((w + 6) % 7);
}

int Date::weekNumber() const {
    int dow = dayOfWeek();
    Date thu = addDays(3 - dow);
    Date jan4(thu.year, 1, 4);
    int jan4Dow = jan4.dayOfWeek();
    Date week1Mon = jan4.addDays(-jan4Dow);
    Date thisMonday = addDays(-dow);
    return 1 + (thisMonday.toDays() - week1Mon.toDays()) / 7;
}

int Date::daysInMonth() const {
    static const int days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (month == 2 && (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0))) return 29;
    return days[month - 1];
}

Date Date::addDays(int n) const { return fromDays(toDays() + n); }
Date Date::mondayOfWeek() const { return addDays(-dayOfWeek()); }

std::string Date::monthName() const { return (month>=1&&month<=12) ? g_monthNames[month-1] : "???"; }
std::string Date::shortMonthName() const { return (month>=1&&month<=12) ? g_shortMonthNames[month-1] : "???"; }
std::string Date::shortDayName() const { int d=dayOfWeek(); return (d>=0&&d<=6) ? g_shortDayNames[d] : "???"; }
std::string Date::fullDayName() const { int d=dayOfWeek(); return (d>=0&&d<=6) ? g_fullDayNames[d] : "???"; }

std::string Date::format() const {
    char buf[12];
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d", year, month, day);
    return buf;
}

Date Date::fromString(const std::string& s) {
    int y = 0, m = 0, d = 0;
    if (sscanf(s.c_str(), "%d-%d-%d", &y, &m, &d) == 3 && y > 0 && m >= 1 && m <= 12 && d >= 1 && d <= 31)
        return Date(y, m, d);
    return Date();
}

Date Date::today() {
    time_t t = time(nullptr);
    struct tm lt;
#ifdef _WIN32
    localtime_s(&lt, &t);
#else
    localtime_r(&t, &lt);
#endif
    return Date(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday);
}

std::string Time::format() const {
    char buf[6];
    snprintf(buf, sizeof(buf), "%02d:%02d", hour(), minute());
    return buf;
}

Time Time::now() {
    time_t t = time(nullptr);
    struct tm lt;
#ifdef _WIN32
    localtime_s(&lt, &t);
#else
    localtime_r(&t, &lt);
#endif
    return Time(lt.tm_hour, lt.tm_min);
}

Time Time::fromString(const std::string& s) {
    int h = 0, m = 0;
    sscanf(s.c_str(), "%d:%d", &h, &m);
    return Time(std::clamp(h, 0, 23), std::clamp(m, 0, 59));
}
