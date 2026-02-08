#include "weekview.h"
#include "activitydialog.h"

#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QMouseEvent>
#include <QContextMenuEvent>
#include <QMenu>
#include <QAction>
#include <QDateTime>
#include <QUuid>
#include <QLocale>

// ── constructor ──────────────────────────────────────────────────────────────

WeekView::WeekView(QWidget *parent)
    : QWidget(parent)
    , m_weekStart(mondayOfWeek(QDate::currentDate()))
    , m_timer(new QTimer(this))
    , m_activityManager(nullptr)
{
    setMinimumSize(700, 500);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    connect(m_timer, &QTimer::timeout, this, &WeekView::updateCurrentTime);
    m_timer->start(30000); // 30 seconds
}

// ── public ───────────────────────────────────────────────────────────────────

void WeekView::setActivityManager(ActivityManager *manager)
{
    m_activityManager = manager;
    update();
}

QDate WeekView::weekStart() const
{
    return m_weekStart;
}

// ── public slots ─────────────────────────────────────────────────────────────

void WeekView::goToNextWeek()
{
    m_weekStart = m_weekStart.addDays(7);
    emit weekChanged(m_weekStart);
    update();
}

void WeekView::goToPreviousWeek()
{
    m_weekStart = m_weekStart.addDays(-7);
    emit weekChanged(m_weekStart);
    update();
}

void WeekView::goToCurrentWeek()
{
    m_weekStart = mondayOfWeek(QDate::currentDate());
    emit weekChanged(m_weekStart);
    update();
}

// ── layout helpers ───────────────────────────────────────────────────────────

int WeekView::headerHeight() const { return HEADER_HEIGHT; }
int WeekView::timeGutterWidth() const { return TIME_GUTTER_WIDTH; }

int WeekView::dayColumnWidth() const
{
    return (width() - timeGutterWidth()) / 7;
}

int WeekView::calendarTop() const { return headerHeight(); }
int WeekView::calendarBottom() const { return height(); }

double WeekView::pixelsPerMinute() const
{
    return static_cast<double>(calendarBottom() - calendarTop()) / (24.0 * 60.0);
}

int WeekView::xForDay(int dayIndex) const
{
    return timeGutterWidth() + dayIndex * dayColumnWidth();
}

int WeekView::yForTime(const QTime &time) const
{
    int mins = time.hour() * 60 + time.minute();
    return calendarTop() + static_cast<int>(mins * pixelsPerMinute());
}

// ── private helpers ──────────────────────────────────────────────────────────

QDate WeekView::mondayOfWeek(const QDate &date) const
{
    // Qt: Monday = 1 ... Sunday = 7
    int dow = date.dayOfWeek(); // 1-based, Monday=1
    return date.addDays(-(dow - 1));
}

int WeekView::dayColumnAt(int x) const
{
    int col = (x - timeGutterWidth()) / dayColumnWidth();
    if (col < 0) col = 0;
    if (col > 6) col = 6;
    return col;
}

QTime WeekView::timeAtY(int y) const
{
    double mins = (y - calendarTop()) / pixelsPerMinute();
    if (mins < 0) mins = 0;
    if (mins > 24 * 60 - 1) mins = 24 * 60 - 1;
    int totalMins = static_cast<int>(mins);
    return QTime(totalMins / 60, totalMins % 60);
}

void WeekView::updateCurrentTime()
{
    update(); // repaint so the red time indicator moves
}

// ── painting ─────────────────────────────────────────────────────────────────

void WeekView::paintEvent(QPaintEvent * /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    const QColor bgColor(0x16, 0x21, 0x3e);
    const QColor gridColor(0x2a, 0x2a, 0x4a);
    const QColor headerBg(0x0f, 0x34, 0x60);
    const QColor textColor(0xea, 0xea, 0xea);
    const QColor accentColor(0xe9, 0x45, 0x60);

    const int colW = dayColumnWidth();
    const int gutterW = timeGutterWidth();
    const int hdrH = headerHeight();
    const int calTop = calendarTop();
    const int calBot = calendarBottom();

    // ── background ───────────────────────────────────────────────────────
    p.fillRect(rect(), bgColor);

    // ── header background ────────────────────────────────────────────────
    p.fillRect(QRect(0, 0, width(), hdrH), headerBg);

    // ── day column headers ───────────────────────────────────────────────
    static const char *dayNames[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
    QDate today = QDate::currentDate();

    QFont headerFont = font();
    headerFont.setPointSize(11);
    headerFont.setBold(true);
    p.setFont(headerFont);

    for (int i = 0; i < 7; ++i) {
        QDate dayDate = m_weekStart.addDays(i);
        int x = xForDay(i);

        // highlight current day
        if (dayDate == today) {
            p.fillRect(QRect(x, 0, colW, hdrH), accentColor);
        }

        QString label = QString("%1 %2").arg(dayNames[i]).arg(dayDate.day());
        QRect headerRect(x, 0, colW, hdrH);
        p.setPen(textColor);
        p.drawText(headerRect, Qt::AlignCenter, label);
    }

    // ── navigation arrows in header ─────────────────────────────────────
    {
        p.setPen(Qt::NoPen);

        // Left arrow (prev week) - in the gutter area
        QRect leftArrowRect(8, hdrH / 2 - 15, 30, 30);
        p.setBrush(QColor(255, 255, 255, 40));
        p.drawRoundedRect(leftArrowRect, 6, 6);
        QPainterPath leftArrow;
        leftArrow.moveTo(28, hdrH / 2 - 8);
        leftArrow.lineTo(16, hdrH / 2);
        leftArrow.lineTo(28, hdrH / 2 + 8);
        p.setBrush(textColor);
        p.drawPath(leftArrow);

        // Right arrow (next week) - after the last day column
        int rightX = xForDay(7) - 38;
        QRect rightArrowRect(rightX, hdrH / 2 - 15, 30, 30);
        p.setBrush(QColor(255, 255, 255, 40));
        p.drawRoundedRect(rightArrowRect, 6, 6);
        QPainterPath rightArrow;
        rightArrow.moveTo(rightX + 10, hdrH / 2 - 8);
        rightArrow.lineTo(rightX + 22, hdrH / 2);
        rightArrow.lineTo(rightX + 10, hdrH / 2 + 8);
        p.setBrush(textColor);
        p.drawPath(rightArrow);
    }

    // ── time gutter hour labels ──────────────────────────────────────────
    QFont gutterFont = font();
    gutterFont.setPointSize(9);
    p.setFont(gutterFont);
    p.setPen(textColor);

    for (int h = 0; h < HOURS_DISPLAYED; ++h) {
        int y = yForTime(QTime(h, 0));
        QString hourStr = QString("%1:00").arg(h, 2, 10, QChar('0'));
        QRect labelRect(0, y + 2, gutterW - 6, 16);
        p.drawText(labelRect, Qt::AlignRight | Qt::AlignTop, hourStr);
    }

    // ── horizontal hour grid lines ───────────────────────────────────────
    QPen gridPen(gridColor, 1);
    p.setPen(gridPen);

    for (int h = 0; h < HOURS_DISPLAYED; ++h) {
        int y = yForTime(QTime(h, 0));
        p.drawLine(gutterW, y, width(), y);
    }

    // ── vertical day separators ──────────────────────────────────────────
    for (int i = 0; i <= 7; ++i) {
        int x = xForDay(i);
        p.drawLine(x, calTop, x, calBot);
    }

    // ── month boundary line ──────────────────────────────────────────────
    for (int i = 0; i < 6; ++i) {
        QDate thisDay = m_weekStart.addDays(i);
        QDate nextDay = m_weekStart.addDays(i + 1);
        if (thisDay.month() != nextDay.month()) {
            int x = xForDay(i + 1);
            QPen monthPen(accentColor, 2, Qt::DashLine);
            p.setPen(monthPen);
            p.drawLine(x, 0, x, calBot);
            break;
        }
    }

    // ── activities ───────────────────────────────────────────────────────
    if (m_activityManager) {
        QFont actFont = font();
        actFont.setPointSize(9);
        actFont.setBold(true);
        p.setFont(actFont);

        for (int day = 0; day < 7; ++day) {
            QVector<Activity> acts = m_activityManager->activitiesForDay(day);
            for (const Activity &act : acts) {
                int x = xForDay(day) + 2;
                int y1 = yForTime(act.startTime);
                int y2 = yForTime(act.endTime);
                int w = colW - 4;
                int h = y2 - y1;
                if (h < 18) h = 18; // minimum visible height

                QColor fill = act.color;
                fill.setAlpha(180);
                p.setBrush(fill);
                p.setPen(Qt::NoPen);
                p.drawRoundedRect(QRect(x, y1, w, h), 5, 5);

                // title text
                p.setPen(textColor);
                QRect textRect(x + 4, y1 + 2, w - 8, h - 4);
                p.drawText(textRect, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, act.title);
            }
        }
    }

    // ── red current-time indicator line ──────────────────────────────────
    bool isCurrentWeek = (m_weekStart == mondayOfWeek(today));
    if (isCurrentWeek) {
        int todayIndex = today.dayOfWeek() - 1; // 0=Mon..6=Sun
        QTime now = QTime::currentTime();
        int y = yForTime(now);
        int x = xForDay(todayIndex);

        QPen redPen(accentColor, 2);
        p.setPen(redPen);
        p.drawLine(x, y, x + colW, y);

        // small red dot at left edge
        p.setBrush(accentColor);
        p.setPen(Qt::NoPen);
        p.drawEllipse(QPoint(x, y), 5, 5);
    }
}

// ── interaction ──────────────────────────────────────────────────────────────

void WeekView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && event->pos().y() < headerHeight()) {
        // Left arrow area
        QRect leftArrowRect(8, headerHeight() / 2 - 15, 30, 30);
        if (leftArrowRect.contains(event->pos())) {
            goToPreviousWeek();
            return;
        }
        // Right arrow area
        int rightX = xForDay(7) - 38;
        QRect rightArrowRect(rightX, headerHeight() / 2 - 15, 30, 30);
        if (rightArrowRect.contains(event->pos())) {
            goToNextWeek();
            return;
        }
    }
    QWidget::mousePressEvent(event);
}

void WeekView::contextMenuEvent(QContextMenuEvent *event)
{
    if (!m_activityManager) return;

    int dayIdx = dayColumnAt(event->pos().x());
    QTime clickedTime = timeAtY(event->pos().y());

    // Check if we clicked on an existing activity
    Activity clickedActivity;
    bool foundActivity = false;
    QVector<Activity> dayActivities = m_activityManager->activitiesForDay(dayIdx);
    for (const Activity &a : dayActivities) {
        int y1 = yForTime(a.startTime);
        int y2 = yForTime(a.endTime);
        if (event->pos().y() >= y1 && event->pos().y() <= y2) {
            clickedActivity = a;
            foundActivity = true;
            break;
        }
    }

    QMenu menu(this);
    QAction *addAction = menu.addAction("Add Activity...");
    QAction *editAction = nullptr;
    QAction *deleteAction = nullptr;
    if (foundActivity) {
        editAction = menu.addAction("Edit \"" + clickedActivity.title + "\"...");
        deleteAction = menu.addAction("Delete \"" + clickedActivity.title + "\"");
    }

    QAction *chosen = menu.exec(event->globalPos());
    if (!chosen) return;

    if (chosen == addAction) {
        Activity act;
        act.dayOfWeek = dayIdx;
        act.startTime = QTime(clickedTime.hour(), 0);
        act.endTime = QTime(qMin(clickedTime.hour() + 1, 23), 0);

        ActivityDialog dlg(act, this);
        if (dlg.exec() == QDialog::Accepted) {
            Activity newAct = dlg.getActivity();
            m_activityManager->addActivity(newAct);
            emit activityAdded();
            update();
        }
    } else if (chosen == editAction && foundActivity) {
        ActivityDialog dlg(clickedActivity, this);
        if (dlg.exec() == QDialog::Accepted) {
            Activity updated = dlg.getActivity();
            updated.id = clickedActivity.id;
            m_activityManager->updateActivity(updated);
            emit activityAdded();
            update();
        }
    } else if (chosen == deleteAction && foundActivity) {
        m_activityManager->removeActivity(clickedActivity.id);
        emit activityAdded();
        update();
    }
}
