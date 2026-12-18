#pragma once

#include <QDialog>
#include <QSpinBox>
#include <QCheckBox>
#include <QComboBox>
#include <QPushButton>

/**
 * @brief SimulationSetupDialog configures airport simulation parameters prior to launching.
 * 
 * Supports selecting 1 to 8 active runways, toggling autonomous traffic generation,
 * toggling random dynamic events, and setting initial simulation tick rates.
 */
class SimulationSetupDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SimulationSetupDialog(QWidget* parent = nullptr);
    ~SimulationSetupDialog() override = default;

    int getRunwayCount() const;
    bool isAutoAircraftGenerationEnabled() const;
    bool isAutoEventsEnabled() const;
    double getInitialSpeed() const;

private:
    void setupUi();

    QSpinBox*  m_runwayCountSpin;
    QCheckBox* m_autoAircraftCheck;
    QCheckBox* m_autoEventsCheck;
    QComboBox* m_speedCombo;

    QPushButton* m_applyButton;
    QPushButton* m_cancelButton;
};
