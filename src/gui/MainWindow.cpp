#include "MainWindow.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QHeaderView>
#include <QDateTime>
#include <QFrame>
#include <QGroupBox>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_tabWidget(nullptr)
    , m_operationsTab(nullptr)
    , m_dsTab(nullptr)
    , m_statsTab(nullptr)
    , m_airportView(nullptr)
    , m_aircraftTable(nullptr)
    , m_runwayTable(nullptr)
    , m_eventLogText(nullptr)
{
    // Register Aircraft type with Qt meta-object system for cross-thread signals
    qRegisterMetaType<Aircraft>("Aircraft");

    setWindowTitle("Intelligent Airport Runway Scheduling & Control System");
    resize(1440, 900);
    setMinimumSize(1024, 680);

    setupUi();
    applyDarkTheme();

    // Default starting state
    setSimulationStatus("READY");

    // Load initial mock data so the dashboard is immediately visible for testing
    //loadMockData();
}

void MainWindow::setupUi()
{
    auto* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    auto* rootLayout = new QVBoxLayout(centralWidget);
    rootLayout->setContentsMargins(12, 10, 12, 10);
    rootLayout->setSpacing(8);

    // 1. Top Control Bar
    setupTopControlBar();
    rootLayout->addWidget(m_statusBadge->parentWidget());

    // 2. Main Tab Widget
    m_tabWidget = new QTabWidget(this);
    setupOperationsTab();
    setupDataStructuresTab();
    setupStatisticsTab();

    m_tabWidget->addTab(m_operationsTab, "Airport Operations");
    m_tabWidget->addTab(m_dsTab, "Data Structures Visualizer (Member 6)");
    m_tabWidget->addTab(m_statsTab, "Analytics & Statistics (Member 6)");

    rootLayout->addWidget(m_tabWidget);
}

void MainWindow::setupTopControlBar()
{
    auto* topContainer = new QFrame(this);
    topContainer->setObjectName("topBarContainer");

    auto* topLayout = new QHBoxLayout(topContainer);
    topLayout->setContentsMargins(14, 8, 14, 8);
    topLayout->setSpacing(12);

    // App Branding Title
    auto* titleLabel = new QLabel("AIRPORT CONTROL DASHBOARD", topContainer);
    titleLabel->setStyleSheet("font-size: 14px; font-weight: 800; color: #38bdf8; letter-spacing: 1px;");
    topLayout->addWidget(titleLabel);

    // Simulation Status Pill
    m_statusBadge = new QLabel("STATUS: READY", topContainer);
    m_statusBadge->setObjectName("statusBadge");
    m_statusBadge->setAlignment(Qt::AlignCenter);
    m_statusBadge->setFixedSize(140, 28);
    topLayout->addWidget(m_statusBadge);

    topLayout->addSpacing(16);

    // Control Buttons
    m_startButton = new QPushButton("Start", topContainer);
    m_startButton->setObjectName("btnStart");
    m_startButton->setCursor(Qt::PointingHandCursor);
    connect(m_startButton, &QPushButton::clicked, this, &MainWindow::onStartClicked);
    topLayout->addWidget(m_startButton);

    m_pauseButton = new QPushButton("Pause", topContainer);
    m_pauseButton->setObjectName("btnPause");
    m_pauseButton->setCursor(Qt::PointingHandCursor);
    m_pauseButton->setEnabled(false);
    connect(m_pauseButton, &QPushButton::clicked, this, &MainWindow::onPauseClicked);
    topLayout->addWidget(m_pauseButton);

    m_resumeButton = new QPushButton("Resume", topContainer);
    m_resumeButton->setObjectName("btnResume");
    m_resumeButton->setCursor(Qt::PointingHandCursor);
    m_resumeButton->setEnabled(false);
    connect(m_resumeButton, &QPushButton::clicked, this, &MainWindow::onResumeClicked);
    topLayout->addWidget(m_resumeButton);

    // Speed Selector
    auto* speedLabel = new QLabel("Speed:", topContainer);
    speedLabel->setStyleSheet("color: #94a3b8; font-weight: bold;");
    topLayout->addWidget(speedLabel);

    m_speedCombo = new QComboBox(topContainer);
    m_speedCombo->addItem("0.5x", 0.5);
    m_speedCombo->addItem("1.0x", 1.0);
    m_speedCombo->addItem("2.0x", 2.0);
    m_speedCombo->addItem("4.0x", 4.0);
    m_speedCombo->setCurrentIndex(1); // 1.0x default
    connect(m_speedCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onSpeedSelectionChanged);
    topLayout->addWidget(m_speedCombo);

    topLayout->addStretch();

    // Dialog Actions
    m_setupButton = new QPushButton("Setup Airfield", topContainer);
    m_setupButton->setObjectName("btnSetup");
    m_setupButton->setCursor(Qt::PointingHandCursor);
    connect(m_setupButton, &QPushButton::clicked, this, &MainWindow::onOpenSetupDialog);
    topLayout->addWidget(m_setupButton);

    m_addAircraftButton = new QPushButton("+ Add Aircraft", topContainer);
    m_addAircraftButton->setObjectName("btnAddAircraft");
    m_addAircraftButton->setCursor(Qt::PointingHandCursor);
    connect(m_addAircraftButton, &QPushButton::clicked, this, &MainWindow::onOpenAddAircraftDialog);
    topLayout->addWidget(m_addAircraftButton);
}

void MainWindow::setupOperationsTab()
{
    m_operationsTab = new QWidget(this);
    auto* opLayout = new QHBoxLayout(m_operationsTab);
    opLayout->setContentsMargins(4, 8, 4, 4);

    // Horizontal Splitter dividing Left Airport Screen from Right Telemetry Panel
    auto* mainSplitter = new QSplitter(Qt::Horizontal, m_operationsTab);
    mainSplitter->setHandleWidth(4);

    // LEFT: Airport 2D Graphics Canvas
    m_airportView = new AirportView(mainSplitter);
    m_airportView->setMinimumWidth(550);
    mainSplitter->addWidget(m_airportView);

    // RIGHT: Controls, Tables, and Live Log Container
    auto* rightWidget = new QWidget(mainSplitter);
    auto* rightLayout = new QVBoxLayout(rightWidget);
    rightLayout->setContentsMargins(6, 0, 0, 0);
    rightLayout->setSpacing(8);

    // --- Statistics KPI Cards ---
    auto* statsFrame = new QFrame(rightWidget);
    statsFrame->setObjectName("kpiContainer");
    auto* statsLayout = new QHBoxLayout(statsFrame);
    statsLayout->setContentsMargins(8, 8, 8, 8);
    statsLayout->setSpacing(8);

    auto createKpiCard = [](const QString& label, QLabel*& valLabel, const QString& accentColor) {
        auto* card = new QFrame();
        card->setObjectName("kpiCard");
        auto* l = new QVBoxLayout(card);
        l->setContentsMargins(6, 4, 6, 4);
        l->setSpacing(2);
        
        auto* title = new QLabel(label);
        title->setStyleSheet("font-size: 10px; color: #94a3b8; font-weight: bold;");
        valLabel = new QLabel("0");
        valLabel->setStyleSheet(QString("font-size: 17px; font-weight: 800; color: %1;").arg(accentColor));
        l->addWidget(title);
        l->addWidget(valLabel);
        return card;
    };

    statsLayout->addWidget(createKpiCard("WAITING", m_statWaitingVal, "#38bdf8"));
    statsLayout->addWidget(createKpiCard("LANDED", m_statLandedVal, "#4ade80"));
    statsLayout->addWidget(createKpiCard("DEPARTED", m_statDepartedVal, "#a855f7"));
    statsLayout->addWidget(createKpiCard("EMERGENCIES", m_statEmergenciesVal, "#ef4444"));
    statsLayout->addWidget(createKpiCard("AVG WAIT", m_statAvgWaitVal, "#f59e0b"));

    rightLayout->addWidget(statsFrame);

    // Vertical Splitter for Tables and Event Log
    auto* tablesSplitter = new QSplitter(Qt::Vertical, rightWidget);
    tablesSplitter->setHandleWidth(4);

    // 1. Waiting Aircraft Table
    auto* aircraftBox = new QGroupBox("Aircraft Queue (Priority Queue / Heap View)", tablesSplitter);
    auto* aircraftLayout = new QVBoxLayout(aircraftBox);
    aircraftLayout->setContentsMargins(6, 8, 6, 6);

    m_aircraftTable = new QTableWidget(aircraftBox);
    m_aircraftTable->setColumnCount(7);
    m_aircraftTable->setHorizontalHeaderLabels({"Callsign", "Type", "Priority", "Fuel", "Pax", "Delay", "Status"});
    m_aircraftTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_aircraftTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_aircraftTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_aircraftTable->setAlternatingRowColors(true);
    aircraftLayout->addWidget(m_aircraftTable);
    tablesSplitter->addWidget(aircraftBox);

    // 2. Runway Status Table
    auto* runwayBox = new QGroupBox("Runway Telemetry (1 to 8 Runways)", tablesSplitter);
    auto* runwayLayout = new QVBoxLayout(runwayBox);
    runwayLayout->setContentsMargins(6, 8, 6, 6);

    m_runwayTable = new QTableWidget(runwayBox);
    m_runwayTable->setColumnCount(3);
    m_runwayTable->setHorizontalHeaderLabels({"Runway", "Status", "Assigned Aircraft"});
    m_runwayTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_runwayTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_runwayTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    runwayLayout->addWidget(m_runwayTable);
    tablesSplitter->addWidget(runwayBox);

    // 3. Live Event Log
    auto* logBox = new QGroupBox("System Event Log (Member 5 Integration)", tablesSplitter);
    auto* logLayout = new QVBoxLayout(logBox);
    logLayout->setContentsMargins(6, 8, 6, 6);

    m_eventLogText = new QTextEdit(logBox);
    m_eventLogText->setReadOnly(true);
    m_eventLogText->setFont(QFont("Consolas", 9));
    logLayout->addWidget(m_eventLogText);
    tablesSplitter->addWidget(logBox);

    // Proportional splitter sizing
    tablesSplitter->setSizes({220, 140, 160});
    rightLayout->addWidget(tablesSplitter);

    mainSplitter->addWidget(rightWidget);
    mainSplitter->setSizes({820, 580});

    opLayout->addWidget(mainSplitter);
}

void MainWindow::setupDataStructuresTab()
{
    m_dsTab = new QWidget(this);
    auto* layout = new QVBoxLayout(m_dsTab);
    layout->setContentsMargins(20, 20, 20, 20);

    m_dsPlaceholderWidget = new QFrame(m_dsTab);
    m_dsPlaceholderWidget->setObjectName("placeholderFrame");
    auto* phLayout = new QVBoxLayout(m_dsPlaceholderWidget);
    phLayout->setAlignment(Qt::AlignCenter);

    auto* title = new QLabel("DATA STRUCTURES VISUALIZER INTEGRATION AREA", m_dsPlaceholderWidget);
    title->setStyleSheet("font-size: 16px; font-weight: bold; color: #38bdf8;");
    auto* desc = new QLabel("Member 6 will integrate their Max-Heap / Priority Queue & Graph Taxiway visualizer here.\n"
                            "Integration interface: MainWindow::setDataStructuresWidget(QWidget*)", m_dsPlaceholderWidget);
    desc->setStyleSheet("color: #94a3b8; font-size: 13px;");
    desc->setAlignment(Qt::AlignCenter);

    phLayout->addWidget(title);
    phLayout->addSpacing(10);
    phLayout->addWidget(desc);

    layout->addWidget(m_dsPlaceholderWidget);
}

void MainWindow::setupStatisticsTab()
{
    m_statsTab = new QWidget(this);
    auto* layout = new QVBoxLayout(m_statsTab);
    layout->setContentsMargins(20, 20, 20, 20);

    m_statsPlaceholderWidget = new QFrame(m_statsTab);
    m_statsPlaceholderWidget->setObjectName("placeholderFrame");
    auto* phLayout = new QVBoxLayout(m_statsPlaceholderWidget);
    phLayout->setAlignment(Qt::AlignCenter);

    auto* title = new QLabel("ADVANCED ANALYTICS & SIMULATION METRICS", m_statsPlaceholderWidget);
    title->setStyleSheet("font-size: 16px; font-weight: bold; color: #38bdf8;");
    auto* desc = new QLabel("Member 6's throughput charts, delay histograms, and resource utilization graphs will dock here.\n"
                            "Integration interface: MainWindow::setStatisticsWidget(QWidget*)", m_statsPlaceholderWidget);
    desc->setStyleSheet("color: #94a3b8; font-size: 13px;");
    desc->setAlignment(Qt::AlignCenter);

    phLayout->addWidget(title);
    phLayout->addSpacing(10);
    phLayout->addWidget(desc);

    layout->addWidget(m_statsPlaceholderWidget);
}

// ============================================================================
// PUBLIC INTEGRATION API (Called by Team Leader's SimulationController)
// ============================================================================

void MainWindow::updateAircraftList(const std::vector<Aircraft>& aircraftList)
{
    m_aircraftTable->setRowCount(static_cast<int>(aircraftList.size()));

    for (size_t i = 0; i < aircraftList.size(); ++i)
    {
        const auto& a = aircraftList[i];

        auto* idItem = new QTableWidgetItem(QString::fromStdString(a.flightId));
        auto* typeItem = new QTableWidgetItem(a.type == FlightType::Landing ? "Landing" : "Takeoff");
        auto* prioItem = new QTableWidgetItem(QString::number(a.priorityScore));
        auto* fuelItem = new QTableWidgetItem(QString("%1%").arg(a.fuelLevel));
        auto* paxItem = new QTableWidgetItem(QString("%1 (%2)").arg(a.passengerCount).arg(a.connectingPassengers));
        auto* delayItem = new QTableWidgetItem(QString("%1 min").arg(a.delayMinutes));

        QString statusStr;
        switch (a.status) {
            case AircraftStatus::Waiting:    statusStr = "Waiting"; break;
            case AircraftStatus::Taxiing:    statusStr = "Taxiing"; break;
            case AircraftStatus::Landing:    statusStr = "Landing"; break;
            case AircraftStatus::TakingOff:  statusStr = "Takeoff"; break;
            case AircraftStatus::Completed:  statusStr = "Completed"; break;
            case AircraftStatus::Emergency:  statusStr = "EMERGENCY"; break;
            case AircraftStatus::Cancelled:  statusStr = "Cancelled"; break;
        }
        auto* statusItem = new QTableWidgetItem(statusStr);

        // Emergency Visual Highlight
        if (a.emergency || a.status == AircraftStatus::Emergency) {
            idItem->setForeground(QBrush(QColor(239, 68, 68)));
            statusItem->setForeground(QBrush(QColor(239, 68, 68)));
            statusItem->setFont(QFont("Segoe UI", 9, QFont::Bold));
        } else if (a.fuelLevel < 25) {
            fuelItem->setForeground(QBrush(QColor(245, 158, 11)));
        }

        m_aircraftTable->setItem(static_cast<int>(i), 0, idItem);
        m_aircraftTable->setItem(static_cast<int>(i), 1, typeItem);
        m_aircraftTable->setItem(static_cast<int>(i), 2, prioItem);
        m_aircraftTable->setItem(static_cast<int>(i), 3, fuelItem);
        m_aircraftTable->setItem(static_cast<int>(i), 4, paxItem);
        m_aircraftTable->setItem(static_cast<int>(i), 5, delayItem);
        m_aircraftTable->setItem(static_cast<int>(i), 6, statusItem);
    }
}

void MainWindow::updateRunwayList(const std::vector<Runway>& runwayList)
{
    m_runwayTable->setRowCount(static_cast<int>(runwayList.size()));

    // Synchronize 2D airport graphics view runway count
    m_airportView->setRunwayCount(static_cast<int>(runwayList.size()));

    for (size_t i = 0; i < runwayList.size(); ++i)
    {
        const auto& r = runwayList[i];

        auto* idItem = new QTableWidgetItem(QString("Runway %1").arg(r.id));

        QString statusStr;
        QColor statusColor;
        switch (r.status) {
            case RunwayStatus::Available:
                statusStr = "Available";
                statusColor = QColor(74, 222, 128);
                break;
            case RunwayStatus::Occupied:
                statusStr = "Occupied";
                statusColor = QColor(248, 113, 113);
                break;
            case RunwayStatus::Closed:
                statusStr = "Closed";
                statusColor = QColor(148, 163, 184);
                break;
            case RunwayStatus::Maintenance:
                statusStr = "Maintenance";
                statusColor = QColor(251, 191, 36);
                break;
            case RunwayStatus::WeatherRestricted:
                statusStr = "Weather Restricted";
                statusColor = QColor(192, 132, 252);
                break;
        }

        auto* statusItem = new QTableWidgetItem(statusStr);
        statusItem->setForeground(QBrush(statusColor));

        QString ac = r.currentAircraft.empty() ? "--" : QString::fromStdString(r.currentAircraft);
        auto* acItem = new QTableWidgetItem(ac);

        m_runwayTable->setItem(static_cast<int>(i), 0, idItem);
        m_runwayTable->setItem(static_cast<int>(i), 1, statusItem);
        m_runwayTable->setItem(static_cast<int>(i), 2, acItem);

        // Update corresponding runway visual element on AirportView
        m_airportView->updateRunwayVisual(r.id, r.status, r.currentAircraft);
    }
}

void MainWindow::addEventLogEntry(const QString& message, const QString& level)
{
    QString timeStr = QDateTime::currentDateTime().toString("hh:mm:ss");
    QString color = "#cbd5e1"; // Default soft white

    if (level == "EMERGENCY" || level == "ERROR") {
        color = "#ef4444";
    } else if (level == "WARNING") {
        color = "#f59e0b";
    } else if (level == "SUCCESS") {
        color = "#22c55e";
    }

    QString html = QString("<span style='color: #64748b;'>[%1]</span> <span style='color: %2;'>%3</span>")
                   .arg(timeStr, color, message.toHtmlEscaped());

    m_eventLogText->append(html);
}

void MainWindow::updateStatistics(int waiting, int landed, int departed, int emergencies, double avgWaitTime)
{
    m_statWaitingVal->setText(QString::number(waiting));
    m_statLandedVal->setText(QString::number(landed));
    m_statDepartedVal->setText(QString::number(departed));
    m_statEmergenciesVal->setText(QString::number(emergencies));
    m_statAvgWaitVal->setText(QString("%1 min").arg(avgWaitTime, 0, 'f', 1));
}

void MainWindow::setSimulationStatus(const QString& status)
{
    m_statusBadge->setText(QString("STATUS: %1").arg(status));

    if (status == "RUNNING") {
        m_statusBadge->setStyleSheet("background-color: rgba(34, 197, 94, 0.2); color: #4ade80; border: 1px solid #22c55e; border-radius: 4px; font-weight: bold;");
        m_startButton->setEnabled(false);
        m_pauseButton->setEnabled(true);
        m_resumeButton->setEnabled(false);
    } else if (status == "PAUSED") {
        m_statusBadge->setStyleSheet("background-color: rgba(245, 158, 11, 0.2); color: #fbbf24; border: 1px solid #f59e0b; border-radius: 4px; font-weight: bold;");
        m_startButton->setEnabled(false);
        m_pauseButton->setEnabled(false);
        m_resumeButton->setEnabled(true);
    } else {
        m_statusBadge->setStyleSheet("background-color: rgba(100, 116, 139, 0.2); color: #94a3b8; border: 1px solid #475569; border-radius: 4px; font-weight: bold;");
        m_startButton->setEnabled(true);
        m_pauseButton->setEnabled(false);
        m_resumeButton->setEnabled(false);
    }
}

void MainWindow::setDataStructuresWidget(QWidget* widget)
{
    if (!widget || !m_dsTab) return;
    delete m_dsPlaceholderWidget;
    m_dsPlaceholderWidget = nullptr;
    m_dsTab->layout()->addWidget(widget);
}

void MainWindow::setStatisticsWidget(QWidget* widget)
{
    if (!widget || !m_statsTab) return;
    delete m_statsPlaceholderWidget;
    m_statsPlaceholderWidget = nullptr;
    m_statsTab->layout()->addWidget(widget);
}

// ============================================================================
// SLOTS & SIGNAL EMITTERS
// ============================================================================

void MainWindow::onStartClicked()
{
    setSimulationStatus("RUNNING");
    addEventLogEntry("Simulation initiated by operator.", "INFO");
    emit startRequested();
}

void MainWindow::onPauseClicked()
{
    setSimulationStatus("PAUSED");
    addEventLogEntry("Simulation paused by operator.", "WARNING");
    emit pauseRequested();
}

void MainWindow::onResumeClicked()
{
    setSimulationStatus("RUNNING");
    addEventLogEntry("Simulation resumed.", "INFO");
    emit resumeRequested();
}

void MainWindow::onSpeedSelectionChanged(int index)
{
    double speed = m_speedCombo->itemData(index).toDouble();
    addEventLogEntry(QString("Simulation pace modified to %1x.").arg(speed), "INFO");
    emit speedChanged(speed);
}

void MainWindow::onOpenAddAircraftDialog()
{
    AddAircraftDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted)
    {
        Aircraft aircraft = dialog.getAircraft();
        addEventLogEntry(QString("Manual aircraft injection: %1 (%2)").arg(
            QString::fromStdString(aircraft.flightId),
            aircraft.type == FlightType::Landing ? "Landing" : "Takeoff"
        ), aircraft.emergency ? "EMERGENCY" : "INFO");

        emit manualAircraftAdded(aircraft);
    }
}

void MainWindow::onOpenSetupDialog()
{
    SimulationSetupDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted)
    {
        int runways = dialog.getRunwayCount();
        bool autoAircraft = dialog.isAutoAircraftGenerationEnabled();
        bool autoEvents = dialog.isAutoEventsEnabled();
        double speed = dialog.getInitialSpeed();

        m_airportView->setRunwayCount(runways);

        addEventLogEntry(QString("Airport configuration updated: %1 runways, Auto-Traffic: %2, Auto-Events: %3")
            .arg(runways).arg(autoAircraft ? "ON" : "OFF").arg(autoEvents ? "ON" : "OFF"), "INFO");

        emit simulationSetupRequested(runways, autoAircraft, autoEvents, speed);
    }
}

// ============================================================================
// [MOCK / TEST ONLY]
// Demonstrates dashboard with realistic data prior to backend integration
// ============================================================================
void MainWindow::loadMockData()
{
    // 1. Mock Aircraft Queue
    std::vector<Aircraft> mockPlanes;

    Aircraft a1;
    a1.flightId = "AI203";
    a1.type = FlightType::Landing;
    a1.fuelLevel = 15;
    a1.emergency = true;
    a1.passengerCount = 210;
    a1.connectingPassengers = 45;
    a1.delayMinutes = 20;
    a1.priorityScore = 1085;
    a1.status = AircraftStatus::Emergency;
    mockPlanes.push_back(a1);

    Aircraft a2;
    a2.flightId = "EK501";
    a2.type = FlightType::Landing;
    a2.fuelLevel = 45;
    a2.emergency = false;
    a2.passengerCount = 380;
    a2.connectingPassengers = 120;
    a2.delayMinutes = 5;
    a2.priorityScore = 155;
    a2.status = AircraftStatus::Waiting;
    mockPlanes.push_back(a2);

    Aircraft a3;
    a3.flightId = "BA117";
    a3.type = FlightType::Takeoff;
    a3.fuelLevel = 90;
    a3.emergency = false;
    a3.passengerCount = 180;
    a3.connectingPassengers = 30;
    a3.delayMinutes = 0;
    a3.priorityScore = 40;
    a3.status = AircraftStatus::Taxiing;
    mockPlanes.push_back(a3);

    Aircraft a4;
    a4.flightId = "UA880";
    a4.type = FlightType::Landing;
    a4.fuelLevel = 28;
    a4.emergency = false;
    a4.passengerCount = 240;
    a4.connectingPassengers = 60;
    a4.delayMinutes = 12;
    a4.priorityScore = 125;
    a4.status = AircraftStatus::Waiting;
    mockPlanes.push_back(a4);

    updateAircraftList(mockPlanes);

    // 2. Mock Runways
    std::vector<Runway> mockRunways;
    Runway r1; r1.id = 1; r1.status = RunwayStatus::Occupied; r1.currentAircraft = "EK501";
    Runway r2; r2.id = 2; r2.status = RunwayStatus::Available; r2.currentAircraft = "";
    Runway r3; r3.id = 3; r3.status = RunwayStatus::Maintenance; r3.currentAircraft = "";
    Runway r4; r4.id = 4; r4.status = RunwayStatus::WeatherRestricted; r4.currentAircraft = "";

    mockRunways.push_back(r1);
    mockRunways.push_back(r2);
    mockRunways.push_back(r3);
    mockRunways.push_back(r4);

    updateRunwayList(mockRunways);

    // 3. Mock Event Logs
    addEventLogEntry("System initialized. 4 runways configured.", "SUCCESS");
    addEventLogEntry("Runway 3 closed for scheduled tarmac maintenance.", "WARNING");
    addEventLogEntry("Crosswind advisory: Runway 4 weather-restricted.", "WARNING");
    addEventLogEntry("AI203 declared Low Fuel EMERGENCY (15% fuel).", "EMERGENCY");
    addEventLogEntry("EK501 cleared for approach on Runway 1.", "INFO");

    // 4. Mock KPI Statistics
    updateStatistics(4, 12, 10, 1, 8.4);

    // 5. Show mock static aircraft in 2D View
    m_airportView->setMockAircraftVisible(true);
}

// ============================================================================
// STYLING (Dark Modern Command-Center Theme)
// ============================================================================
void MainWindow::applyDarkTheme()
{
    QString qss = R"(
        QMainWindow, QWidget {
            background-color: #0b0f17;
            color: #e2e8f0;
            font-family: 'Segoe UI', sans-serif;
            font-size: 12px;
        }

        #topBarContainer {
            background-color: #111827;
            border-bottom: 1px solid #1f293d;
            border-radius: 6px;
        }

        #kpiContainer {
            background-color: #111827;
            border: 1px solid #1f293d;
            border-radius: 6px;
        }

        #kpiCard {
            background-color: #1a2234;
            border: 1px solid #283548;
            border-radius: 5px;
        }

        #placeholderFrame {
            background-color: #111827;
            border: 2px dashed #1e293b;
            border-radius: 8px;
        }

        QGroupBox {
            background-color: #111827;
            border: 1px solid #1e293b;
            border-radius: 6px;
            margin-top: 18px;
            font-weight: bold;
            color: #38bdf8;
            font-size: 11px;
            padding-top: 12px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            padding: 2px 8px;
        }

        QPushButton {
            background-color: #1e293b;
            color: #f1f5f9;
            border: 1px solid #334155;
            padding: 5px 14px;
            border-radius: 4px;
            font-weight: 600;
        }
        QPushButton:hover {
            background-color: #334155;
            border-color: #475569;
        }
        QPushButton:pressed {
            background-color: #0f172a;
        }
        QPushButton:disabled {
            background-color: #0f172a;
            color: #475569;
            border-color: #1e293b;
        }

        #btnStart {
            background-color: #15803d;
            border-color: #16a34a;
        }
        #btnStart:hover {
            background-color: #16a34a;
        }

        #btnPause {
            background-color: #b45309;
            border-color: #d97706;
        }
        #btnPause:hover {
            background-color: #d97706;
        }

        #btnResume {
            background-color: #0284c7;
            border-color: #0369a1;
        }
        #btnResume:hover {
            background-color: #0ea5e9;
        }

        #btnAddAircraft {
            background-color: #4f46e5;
            border-color: #6366f1;
        }
        #btnAddAircraft:hover {
            background-color: #6366f1;
        }

        QTableWidget {
            background-color: #0d121c;
            alternate-background-color: #131a28;
            border: 1px solid #1e293b;
            border-radius: 4px;
            gridline-color: #1e293b;
            selection-background-color: #1e3a8a;
            color: #f8fafc;
        }
        QHeaderView::section {
            background-color: #182234;
            color: #94a3b8;
            padding: 4px 6px;
            border: none;
            border-bottom: 1px solid #29384d;
            font-weight: bold;
            font-size: 11px;
        }

        QTextEdit {
            background-color: #090d14;
            border: 1px solid #1e293b;
            border-radius: 4px;
            color: #cbd5e1;
        }

        QComboBox, QSpinBox, QLineEdit {
            background-color: #1e293b;
            border: 1px solid #334155;
            border-radius: 4px;
            padding: 4px 8px;
            color: #f8fafc;
        }

        QTabWidget::pane {
            border: 1px solid #1e293b;
            background-color: #0b0f17;
            border-radius: 4px;
        }
        QTabBar::tab {
            background-color: #111827;
            color: #94a3b8;
            padding: 7px 16px;
            margin-right: 4px;
            border-top-left-radius: 4px;
            border-top-right-radius: 4px;
            font-weight: 600;
        }
        QTabBar::tab:selected {
            background-color: #1e293b;
            color: #38bdf8;
            border-bottom: 2px solid #38bdf8;
        }
    )";

    setStyleSheet(qss);
}
