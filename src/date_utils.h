#pragma once
#include <string>

struct Date {
    int year = 2026, month = 1, day = 1;

    Date() = default;
    Date(int y, int m, int d) : year(y), month(m), day(d) {}

    bool operator==(const Date& o) const { return year == o.year && month == o.month && day == o.day; }
    bool operator!=(const Date& o) const { return !(*this == o); }
    bool operator<(const Date& o) const;
    bool operator<=(const Date& o) const { return *this < o || *this == o; }

    int toDays() const;
    static Date fromDays(int days);

    int dayOfWeek() const;      // 0=Mon, 6=Sun
    int weekNumber() const;     // ISO 8601
    int daysInMonth() const;

    Date addDays(int n) const;
    Date mondayOfWeek() const;

    std::string monthName() const;
    std::string shortMonthName() const;
    std::string shortDayName() const;
    std::string fullDayName() const;

    std::string format() const;             // "YYYY-MM-DD"
    static Date fromString(const std::string& s);

    static Date today();
};

struct Time {
    int mins = 0;

    Time() = default;
    Time(int h, int m) : mins(h * 60 + m) {}
    explicit Time(int totalMins) : mins(totalMins) {}

    int hour() const { return mins / 60; }
    int minute() const { return mins % 60; }

    bool operator==(const Time& o) const { return mins == o.mins; }
    bool operator!=(const Time& o) const { return mins != o.mins; }
    bool operator<(const Time& o) const { return mins < o.mins; }
    bool operator<=(const Time& o) const { return mins <= o.mins; }
    bool operator>(const Time& o) const { return mins > o.mins; }
    bool operator>=(const Time& o) const { return mins >= o.mins; }

    std::string format() const;
    static Time now();
    static Time fromString(const std::string& s);

    static Time snapToHalfHour(Time t) {
        int snapped = ((t.mins + 15) / 30) * 30;
        if (snapped >= 24 * 60) snapped = 23 * 60 + 30;
        return Time(snapped);
    }
};
