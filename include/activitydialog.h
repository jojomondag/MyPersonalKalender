#ifndef ACTIVITYDIALOG_H
#define ACTIVITYDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QComboBox>
#include <QTimeEdit>
#include <QPushButton>
#include <QColor>
#include "activity.h"

class ActivityDialog : public QDialog {
    Q_OBJECT

public:
    explicit ActivityDialog(QWidget *parent = nullptr);
    explicit ActivityDialog(const Activity &activity, QWidget *parent = nullptr);

    Activity getActivity() const;

private slots:
    void onColorButtonClicked();

private:
    void setupUI();
    void populateFromActivity(const Activity &activity);

    QLineEdit *m_titleEdit;
    QComboBox *m_dayCombo;
    QTimeEdit *m_startTimeEdit;
    QTimeEdit *m_endTimeEdit;
    QPushButton *m_colorButton;
    QColor m_selectedColor;
    QString m_activityId;
};

#endif // ACTIVITYDIALOG_H
