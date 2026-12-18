#include "AddAircraftDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QMessageBox>

AddAircraftDialog::AddAircraftDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("Manual Aircraft Insertion");
    setModal(true);
    resize(420, 380);

    setupUi();
}

void AddAircraftDialog::setupUi()
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(14);
    mainLayout->setContentsMargins(20, 20, 20, 20);

    // Form header
    auto* headerLabel = new QLabel("Register New Aircraft", this);
    headerLabel->setStyleSheet(
        "font-size: 15px; "
        "font-weight: bold; "
        "color: #38bdf8; "
        "margin-bottom: 4px;"
    );
    mainLayout->addWidget(headerLabel);

    auto* formLayout = new QFormLayout();
    formLayout->setLabelAlignment(
        Qt::AlignRight | Qt::AlignVCenter
    );
    formLayout->setSpacing(10);

    // Flight ID input
    m_flightIdEdit = new QLineEdit(this);
    m_flightIdEdit->setPlaceholderText(
        "e.g. AI202, EK501, BA117"
    );
    formLayout->addRow(
        "Flight Callsign *:",
        m_flightIdEdit
    );

    // Flight Type ComboBox
    m_flightTypeCombo = new QComboBox(this);

    m_flightTypeCombo->addItem(
        "Landing",
        static_cast<int>(FlightType::Landing)
    );

    m_flightTypeCombo->addItem(
        "Takeoff",
        static_cast<int>(FlightType::Takeoff)
    );

    formLayout->addRow(
        "Operation Type:",
        m_flightTypeCombo
    );

    // Fuel Level
    m_fuelSpin = new QSpinBox(this);
    m_fuelSpin->setRange(0, 100);
    m_fuelSpin->setValue(85);
    m_fuelSpin->setSuffix(" %");

    formLayout->addRow(
        "Fuel Remaining:",
        m_fuelSpin
    );

    // Passenger Count
    m_passengersSpin = new QSpinBox(this);
    m_passengersSpin->setRange(0, 850);
    m_passengersSpin->setValue(180);

    formLayout->addRow(
        "Passenger Count:",
        m_passengersSpin
    );

    // Connecting Passengers
    m_connectingSpin = new QSpinBox(this);
    m_connectingSpin->setRange(0, 180);
    m_connectingSpin->setValue(35);

    formLayout->addRow(
        "Connecting Pax:",
        m_connectingSpin
    );

    // Delay Minutes
    m_delaySpin = new QSpinBox(this);
    m_delaySpin->setRange(0, 1440);
    m_delaySpin->setValue(0);
    m_delaySpin->setSuffix(" min");

    formLayout->addRow(
        "Schedule Delay:",
        m_delaySpin
    );

    // Emergency Status
    m_emergencyCheck = new QCheckBox(
        "Priority Emergency Condition",
        this
    );

    m_emergencyCheck->setStyleSheet(
        "color: #f87171; "
        "font-weight: bold;"
    );

    formLayout->addRow(
        "Mayday / Priority:",
        m_emergencyCheck
    );

    mainLayout->addLayout(formLayout);

    // Error feedback
    m_errorLabel = new QLabel(this);
    m_errorLabel->setStyleSheet(
        "color: #ef4444; "
        "font-size: 11px;"
    );

    m_errorLabel->setWordWrap(true);
    m_errorLabel->hide();

    mainLayout->addWidget(m_errorLabel);

    // Connecting passengers cannot exceed total passengers
    connect(
        m_passengersSpin,
        QOverload<int>::of(
            &QSpinBox::valueChanged
        ),
        this,
        &AddAircraftDialog::onPassengerCountChanged
    );

    // Buttons
    auto* btnLayout = new QHBoxLayout();

    btnLayout->addStretch();

    m_cancelButton =
        new QPushButton("Cancel", this);

    m_cancelButton->setCursor(
        Qt::PointingHandCursor
    );

    connect(
        m_cancelButton,
        &QPushButton::clicked,
        this,
        &QDialog::reject
    );

    btnLayout->addWidget(m_cancelButton);

    m_addButton =
        new QPushButton("Add Aircraft", this);

    m_addButton->setCursor(
        Qt::PointingHandCursor
    );

    m_addButton->setStyleSheet(
        "background-color: #0284c7; "
        "color: white; "
        "font-weight: bold; "
        "padding: 6px 16px; "
        "border-radius: 4px;"
    );

    connect(
        m_addButton,
        &QPushButton::clicked,
        this,
        &AddAircraftDialog::onAddClicked
    );

    btnLayout->addWidget(m_addButton);

    mainLayout->addLayout(btnLayout);
}

void AddAircraftDialog::onPassengerCountChanged(
    int total
)
{
    m_connectingSpin->setMaximum(total);
}

bool AddAircraftDialog::validateInputs()
{
    QString flightId =
        m_flightIdEdit->text().trimmed();

    if (flightId.isEmpty())
    {
        m_errorLabel->setText(
            "Error: Flight callsign cannot be empty."
        );

        m_errorLabel->show();
        m_flightIdEdit->setFocus();

        return false;
    }

    if (
        m_connectingSpin->value() >
        m_passengersSpin->value()
    )
    {
        m_errorLabel->setText(
            "Error: Connecting passengers cannot "
            "exceed total passenger count."
        );

        m_errorLabel->show();

        return false;
    }

    m_errorLabel->hide();

    return true;
}

void AddAircraftDialog::onAddClicked()
{
    if (!validateInputs())
    {
        return;
    }

    // Populate shared Aircraft structure
    m_createdAircraft.flightId =
        m_flightIdEdit
            ->text()
            .trimmed()
            .toUpper()
            .toStdString();

    m_createdAircraft.type =
        static_cast<FlightType>(
            m_flightTypeCombo
                ->currentData()
                .toInt()
        );

    m_createdAircraft.fuelLevel =
        m_fuelSpin->value();

    m_createdAircraft.passengerCount =
        m_passengersSpin->value();

    m_createdAircraft.connectingPassengers =
        m_connectingSpin->value();

    m_createdAircraft.delayMinutes =
        m_delaySpin->value();

    m_createdAircraft.emergency =
        m_emergencyCheck->isChecked();

    m_createdAircraft.waitingTime = 0;

    m_createdAircraft.assignedRunway = -1;

    // Set initial status
    m_createdAircraft.status =
        m_createdAircraft.emergency
            ? AircraftStatus::Emergency
            : AircraftStatus::Waiting;

    /*
        IMPORTANT:
        The GUI does NOT calculate priority.

        Scheduler::calculatePriority()
        is the single source of truth.
    */
    m_createdAircraft.priorityScore = 0;

    accept();
}

Aircraft AddAircraftDialog::getAircraft() const
{
    return m_createdAircraft;
}