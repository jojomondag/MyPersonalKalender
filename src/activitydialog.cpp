#include "activitydialog.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDialogButtonBox>
#include <QColorDialog>

ActivityDialog::ActivityDialog(QWidget *parent)
    : QDialog(parent),
      m_selectedColor("#e94560")
{
    setWindowTitle("Add Activity");
    setupUI();
}

ActivityDialog::ActivityDialog(const Activity &activity, QWidget *parent)
    : QDialog(parent),
      m_selectedColor("#e94560")
{
    setWindowTitle("Edit Activity");
    setupUI();
    populateFromActivity(activity);
}

void ActivityDialog::setupUI()
{
    setMinimumWidth(350);

    setStyleSheet(
        "QDialog { background-color: #1a1a2e; }"
        "QLabel { color: #eaeaea; }"
        "QLineEdit, QComboBox, QTimeEdit {"
        "  background-color: #16213e;"
        "  color: #eaeaea;"
        "  border: 1px solid #0f3460;"
        "  border-radius: 4px;"
        "  padding: 6px;"
        "}"
        "QComboBox QAbstractItemView {"
        "  background-color: #16213e;"
        "  color: #eaeaea;"
        "  selection-background-color: #0f3460;"
        "}"
        "QPushButton {"
        "  background-color: #e94560;"
        "  color: #eaeaea;"
        "  border: none;"
        "  border-radius: 4px;"
        "  padding: 8px 16px;"
        "}"
        "QPushButton:hover {"
        "  background-color: #c73e54;"
        "}"
    );

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    QFormLayout *formLayout = new QFormLayout();

    // Title
    m_titleEdit = new QLineEdit(this);
    m_titleEdit->setPlaceholderText("Activity name...");
    formLayout->addRow("Title:", m_titleEdit);

    // Day of week
    m_dayCombo = new QComboBox(this);
    m_dayCombo->addItems({"Monday", "Tuesday", "Wednesday", "Thursday",
                          "Friday", "Saturday", "Sunday"});
    formLayout->addRow("Day:", m_dayCombo);

    // Start time
    m_startTimeEdit = new QTimeEdit(this);
    m_startTimeEdit->setDisplayFormat("HH:mm");
    m_startTimeEdit->setTime(QTime(9, 0));
    formLayout->addRow("Start Time:", m_startTimeEdit);

    // End time
    m_endTimeEdit = new QTimeEdit(this);
    m_endTimeEdit->setDisplayFormat("HH:mm");
    m_endTimeEdit->setTime(QTime(10, 0));
    formLayout->addRow("End Time:", m_endTimeEdit);

    // Color button
    m_colorButton = new QPushButton(this);
    m_colorButton->setFixedHeight(32);
    m_colorButton->setText("Choose Color");
    m_colorButton->setStyleSheet(
        QString("QPushButton { background-color: %1; color: #eaeaea; border: none; border-radius: 4px; padding: 8px 16px; }"
                "QPushButton:hover { background-color: %1; }")
        .arg(m_selectedColor.name()));
    connect(m_colorButton, &QPushButton::clicked, this, &ActivityDialog::onColorButtonClicked);
    formLayout->addRow("Color:", m_colorButton);

    mainLayout->addLayout(formLayout);
    mainLayout->addSpacing(10);

    // OK / Cancel buttons
    QDialogButtonBox *buttonBox = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttonBox->setStyleSheet(
        "QPushButton { background-color: #e94560; color: #eaeaea; border: none; border-radius: 4px; padding: 8px 16px; }"
        "QPushButton:hover { background-color: #c73e54; }"
    );
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    mainLayout->addWidget(buttonBox);
}

void ActivityDialog::populateFromActivity(const Activity &activity)
{
    m_activityId = activity.id;
    m_titleEdit->setText(activity.title);
    m_dayCombo->setCurrentIndex(activity.dayOfWeek);
    m_startTimeEdit->setTime(activity.startTime);
    m_endTimeEdit->setTime(activity.endTime);
    m_selectedColor = activity.color;
    m_colorButton->setStyleSheet(
        QString("QPushButton { background-color: %1; color: #eaeaea; border: none; border-radius: 4px; padding: 8px 16px; }"
                "QPushButton:hover { background-color: %1; }")
        .arg(m_selectedColor.name()));
}

Activity ActivityDialog::getActivity() const
{
    Activity a;
    a.id = m_activityId;
    a.title = m_titleEdit->text();
    a.dayOfWeek = m_dayCombo->currentIndex();
    a.startTime = m_startTimeEdit->time();
    a.endTime = m_endTimeEdit->time();
    a.color = m_selectedColor;
    return a;
}

void ActivityDialog::onColorButtonClicked()
{
    QColor color = QColorDialog::getColor(m_selectedColor, this, "Select Activity Color");
    if (color.isValid()) {
        m_selectedColor = color;
        m_colorButton->setStyleSheet(
            QString("QPushButton { background-color: %1; color: #eaeaea; border: none; border-radius: 4px; padding: 8px 16px; }"
                    "QPushButton:hover { background-color: %1; }")
            .arg(m_selectedColor.name()));
    }
}
