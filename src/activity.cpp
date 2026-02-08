#include "activity.h"
#include <QJsonDocument>
#include <QFile>
#include <QUuid>

// --- Activity ---

QJsonObject Activity::toJson() const
{
    QJsonObject obj;
    obj["id"] = id;
    obj["title"] = title;
    obj["dayOfWeek"] = dayOfWeek;
    obj["startTime"] = startTime.toString("HH:mm");
    obj["endTime"] = endTime.toString("HH:mm");
    obj["color"] = color.name();
    return obj;
}

Activity Activity::fromJson(const QJsonObject &obj)
{
    Activity a;
    a.id = obj["id"].toString();
    a.title = obj["title"].toString();
    a.dayOfWeek = obj["dayOfWeek"].toInt();
    a.startTime = QTime::fromString(obj["startTime"].toString(), "HH:mm");
    a.endTime = QTime::fromString(obj["endTime"].toString(), "HH:mm");
    a.color = QColor(obj["color"].toString());
    return a;
}

// --- ActivityManager ---

ActivityManager::ActivityManager()
{
}

void ActivityManager::addActivity(const Activity &activity)
{
    Activity a = activity;
    a.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_activities.append(a);
}

void ActivityManager::removeActivity(const QString &id)
{
    for (int i = 0; i < m_activities.size(); ++i) {
        if (m_activities[i].id == id) {
            m_activities.removeAt(i);
            return;
        }
    }
}

void ActivityManager::updateActivity(const Activity &activity)
{
    for (int i = 0; i < m_activities.size(); ++i) {
        if (m_activities[i].id == activity.id) {
            m_activities[i] = activity;
            return;
        }
    }
}

QVector<Activity> ActivityManager::activitiesForDay(int dayOfWeek) const
{
    QVector<Activity> result;
    for (const Activity &a : m_activities) {
        if (a.dayOfWeek == dayOfWeek) {
            result.append(a);
        }
    }
    return result;
}

QVector<Activity> ActivityManager::allActivities() const
{
    return m_activities;
}

void ActivityManager::saveToFile(const QString &filePath)
{
    QJsonArray array;
    for (const Activity &a : m_activities) {
        array.append(a.toJson());
    }

    QJsonDocument doc(array);
    QFile file(filePath);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(doc.toJson());
        file.close();
    }
}

void ActivityManager::loadFromFile(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isArray()) {
        return;
    }

    m_activities.clear();
    QJsonArray array = doc.array();
    for (const QJsonValue &val : array) {
        if (val.isObject()) {
            m_activities.append(Activity::fromJson(val.toObject()));
        }
    }
}
