#include "SimulationSetupDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLabel>

SimulationSetupDialog::SimulationSetupDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("Airport Simulation Configuration");
    setModal(true);
    resize(380, 290);

    setupUi();
}

void SimulationSetupDialog::setupUi()
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(14);
    mainLayout->setContentsMargins(20, 20, 20, 20);

    auto* header = new QLabel("Simulation Initial Parameters", this);
    header->setStyleSheet("font-size: 15px; font-weight: bold; color: #38bdf8; margin-bottom: 4px;");
    mainLayout->addWidget(header);

    auto* formLayout = new QFormLayout();
    formLayout->setSpacing(12);

    // Number of runways: 1 to 8
    m_runwayCountSpin = new QSpinBox(this);
    m_runwayCountSpin->setRange(1, 8);
    m_runwayCountSpin->setValue(2);
    m_runwayCountSpin->setToolTip("Configure between 1 and 8 operational runways");
    formLayout->addRow("Active Runways (1 - 8):", m_runwayCountSpin);

    // Auto aircraft generation
    m_autoAircraftCheck = new QCheckBox("Enable Autonomous Aircraft Influx", this);
    m_autoAircraftCheck->setChecked(true);
    formLayout->addRow("Traffic Generation:", m_autoAircraftCheck);

    // Auto events generation
    m_autoEventsCheck = new QCheckBox("Enable Random Weather & Emergencies", this);
    m_autoEventsCheck->setChecked(true);
    formLayout->addRow("Dynamic Events:", m_autoEventsCheck);

    // Initial simulation speed
    m_speedCombo = new QComboBox(this);
    m_speedCombo->addItem("0.5x (Slow Motion)", 0.5);
    m_speedCombo->addItem("1.0x (Real-time Normal)", 1.0);
    m_speedCombo->addItem("2.0x (Accelerated)", 2.0);
    m_speedCombo->addItem("4.0x (High Speed)", 4.0);
    m_speedCombo->setCurrentIndex(1); // Default 1.0x
    formLayout->addRow("Initial Pace:", m_speedCombo);

    mainLayout->addLayout(formLayout);

    // Buttons
    auto* btnLayout = new QHBoxLayout();
    btnLayout->addStretch();

    m_cancelButton = new QPushButton("Cancel", this);
    connect(m_cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    btnLayout->addWidget(m_cancelButton);

    m_applyButton = new QPushButton("Apply Setup", this);
    m_applyButton->setStyleSheet("background-color: #0284c7; color: white; font-weight: bold; padding: 6px 16px; border-radius: 4px;");
    connect(m_applyButton, &QPushButton::clicked, this, &QDialog::accept);
    btnLayout->addWidget(m_applyButton);

    mainLayout->addLayout(btnLayout);
}

int SimulationSetupDialog::getRunwayCount() const
{
    return m_runwayCountSpin->value();
}

bool SimulationSetupDialog::isAutoAircraftGenerationEnabled() const
{
    return m_autoAircraftCheck->isChecked();
}

bool SimulationSetupDialog::isAutoEventsEnabled() const
{
    return m_autoEventsCheck->isChecked();
}

double SimulationSetupDialog::getInitialSpeed() const
{
    return m_speedCombo->currentData().toDouble();
}
