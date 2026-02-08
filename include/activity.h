#ifndef ACTIVITY_H
#define ACTIVITY_H

#include <QString>
#include <QColor>
#include <QJsonObject>
#include <QJsonArray>
#include <QVector>
#include <QTime>

struct Activity {
    QString title;
    int dayOfWeek;       // 0 = Monday, 6 = Sunday
    QTime startTime;
    QTime endTime;
    QColor color;
    QString id;

    QJsonObject toJson() const;
    static Activity fromJson(const QJsonObject &obj);
};

class ActivityManager {
public:
    ActivityManager();

    void addActivity(const Activity &activity);
    void removeActivity(const QString &id);
    void updateActivity(const Activity &activity);
    QVector<Activity> activitiesForDay(int dayOfWeek) const;
    QVector<Activity> allActivities() const;

    void saveToFile(const QString &filePath);
    void loadFromFile(const QString &filePath);

private:
    QVector<Activity> m_activities;
};

#endif // ACTIVITY_H
