#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QTimer>
#include <QDateTime>
#include <QApplication>
#include <QStatusBar>
#include <QCoreApplication>
#include <QDir>
#include <QEvent>
#include <QMouseEvent>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_weekView(nullptr)
    , m_activityManager(new ActivityManager())
    , m_statusLabel(nullptr)
    , m_statusTimer(nullptr)
{
    m_dataFilePath = QCoreApplication::applicationDirPath() + "/activities.json";

    setupUI();
    applyStylesheet();

    m_weekView->setActivityManager(m_activityManager);
    m_activityManager->loadFromFile(m_dataFilePath);

    connect(m_weekView, &WeekView::activityAdded, this, [this]() {
        m_activityManager->saveToFile(m_dataFilePath);
    });

    connect(m_weekView, &WeekView::weekChanged, this, &MainWindow::updateBanner);

    m_statusTimer = new QTimer(this);
    connect(m_statusTimer, &QTimer::timeout, this, &MainWindow::updateBanner);
    m_statusTimer->start(1000);
}

MainWindow::~MainWindow()
{
    delete m_activityManager;
}

void MainWindow::setupUI()
{
    setWindowTitle("My Personal Kalender");
    setMinimumSize(1024, 700);

    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // --- Banner area ---
    QWidget *banner = new QWidget();
    banner->setObjectName("banner");
    banner->setFixedHeight(90);

    QHBoxLayout *bannerLayout = new QHBoxLayout(banner);
    bannerLayout->setContentsMargins(30, 8, 30, 8);

    // Left: Week number
    m_bannerWeekLabel = new QLabel();
    m_bannerWeekLabel->setObjectName("bannerWeek");
    m_bannerWeekLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    // Center: Time
    m_bannerTimeLabel = new QLabel();
    m_bannerTimeLabel->setObjectName("bannerTime");
    m_bannerTimeLabel->setAlignment(Qt::AlignCenter);

    // Right: Month + Year
    m_bannerDateLabel = new QLabel();
    m_bannerDateLabel->setObjectName("bannerDate");
    m_bannerDateLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    bannerLayout->addWidget(m_bannerWeekLabel);
    bannerLayout->addWidget(m_bannerTimeLabel);
    bannerLayout->addWidget(m_bannerDateLabel);

    // Make the center time label clickable (snap to current week)
    m_bannerTimeLabel->setCursor(Qt::PointingHandCursor);
    m_bannerTimeLabel->installEventFilter(this);

    updateBanner();
    mainLayout->addWidget(banner);

    // --- Week view ---
    m_weekView = new WeekView();
    mainLayout->addWidget(m_weekView, 1);

    setCentralWidget(centralWidget);
    statusBar()->hide();
}

void MainWindow::applyStylesheet()
{
    QString style = R"(
        QMainWindow {
            background-color: #1a1a2e;
        }

        #banner {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                stop:0 #0f3460, stop:1 #533483);
            border-bottom: 2px solid #e94560;
        }

        #bannerWeek {
            color: #eaeaea;
            font-size: 22px;
            font-weight: bold;
        }

        #bannerTime {
            color: #ffffff;
            font-size: 32px;
            font-weight: bold;
            letter-spacing: 2px;
        }

        #bannerDate {
            color: #eaeaea;
            font-size: 22px;
            font-weight: bold;
        }

        QScrollBar:vertical {
            background: #1a1a2e;
            width: 10px;
        }

        QScrollBar::handle:vertical {
            background: #0f3460;
            border-radius: 5px;
            min-height: 20px;
        }

        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
    )";

    qApp->setStyleSheet(style);
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == m_bannerTimeLabel && event->type() == QEvent::MouseButtonPress) {
        m_weekView->goToCurrentWeek();
        return true;
    }
    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::updateBanner()
{
    QDateTime now = QDateTime::currentDateTime();

    // Time is always live
    m_bannerTimeLabel->setText(now.toString("dddd  hh:mm:ss AP"));

    // Week and month reflect the displayed week
    QDate displayedMonday = m_weekView ? m_weekView->weekStart() : now.date();
    QDate displayedSunday = displayedMonday.addDays(6);
    int weekNum = displayedMonday.weekNumber();

    m_bannerWeekLabel->setText(QString("Week %1").arg(weekNum));

    // If the week spans two months, show both
    if (displayedMonday.month() != displayedSunday.month()) {
        m_bannerDateLabel->setText(
            displayedMonday.toString("MMM") + " / " +
            displayedSunday.toString("MMM yyyy"));
    } else {
        m_bannerDateLabel->setText(displayedMonday.toString("MMMM yyyy"));
    }
}
