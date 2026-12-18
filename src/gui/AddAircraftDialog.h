#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QLabel>
#include <QPushButton>

#include "../core/Aircraft.h"

/**
 * @brief AddAircraftDialog provides a modal form to manually inject an aircraft into the simulation.
 * 
 * It validates inputs (non-empty Flight ID, fuel 0-100%, valid passenger counts) and constructs
 * an Aircraft object adhering to the team's shared Aircraft model.
 */
class AddAircraftDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AddAircraftDialog(QWidget* parent = nullptr);
    ~AddAircraftDialog() override = default;

    /// Returns the validated Aircraft object after dialog acceptance (QDialog::Accepted)
    Aircraft getAircraft() const;

private slots:
    void onAddClicked();
    void onPassengerCountChanged(int total);

private:
    void setupUi();
    bool validateInputs();

    QLineEdit* m_flightIdEdit;
    QComboBox* m_flightTypeCombo;
    QSpinBox*  m_fuelSpin;
    QSpinBox*  m_passengersSpin;
    QSpinBox*  m_connectingSpin;
    QSpinBox*  m_delaySpin;
    QCheckBox* m_emergencyCheck;
    QLabel*    m_errorLabel;

    QPushButton* m_addButton;
    QPushButton* m_cancelButton;

    Aircraft m_createdAircraft;
};
