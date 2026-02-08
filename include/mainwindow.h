#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include "weekview.h"
#include "activity.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private:
    void setupUI();
    void applyStylesheet();
    void updateBanner();

    WeekView *m_weekView;
    ActivityManager *m_activityManager;
    QLabel *m_statusLabel;
    QLabel *m_bannerWeekLabel;
    QLabel *m_bannerTimeLabel;
    QLabel *m_bannerDateLabel;
    QTimer *m_statusTimer;
    QString m_dataFilePath;
};

#endif // MAINWINDOW_H
