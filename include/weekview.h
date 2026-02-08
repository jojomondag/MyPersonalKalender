#ifndef WEEKVIEW_H
#define WEEKVIEW_H

#include <QWidget>
#include <QDate>
#include <QTimer>
#include "activity.h"

class WeekView : public QWidget {
    Q_OBJECT

public:
    explicit WeekView(QWidget *parent = nullptr);

    void setActivityManager(ActivityManager *manager);

    QDate weekStart() const;

signals:
    void activityAdded();
    void weekChanged(const QDate &weekStart);

public slots:
    void goToNextWeek();
    void goToPreviousWeek();
    void goToCurrentWeek();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    void updateCurrentTime();
    QDate mondayOfWeek(const QDate &date) const;
    int dayColumnAt(int x) const;
    QTime timeAtY(int y) const;

    // Layout helpers
    int headerHeight() const;
    int timeGutterWidth() const;
    int dayColumnWidth() const;
    int calendarTop() const;
    int calendarBottom() const;
    double pixelsPerMinute() const;
    int xForDay(int dayIndex) const;
    int yForTime(const QTime &time) const;

    QDate m_weekStart;          // Monday of displayed week
    QTimer *m_timer;
    ActivityManager *m_activityManager;

    static const int HEADER_HEIGHT = 60;
    static const int TIME_GUTTER_WIDTH = 60;
    static const int HOURS_DISPLAYED = 24;
};

#endif // WEEKVIEW_H
