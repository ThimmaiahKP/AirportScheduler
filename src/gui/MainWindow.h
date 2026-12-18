#pragma once

#include <QMainWindow>
#include <QTableWidget>
#include <QTextEdit>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QTabWidget>
#include <vector>
#include <string>

#include "../core/Aircraft.h"
#include "../core/Runway.h"
#include "AirportView.h"
#include "AddAircraftDialog.h"
#include "SimulationSetupDialog.h"

// Note on Qt Signal Registration:
// Allows custom types like Aircraft to pass safely through Qt signals and slots
Q_DECLARE_METATYPE(Aircraft)

/**
 * @brief MainWindow is the primary command-and-control GUI dashboard for the airport.
 * 
 * It manages the top-down visualizer, waiting queue table, runway telemetry, event logs,
 * simulation statistics, and integration tabs for Member 6's data structures visualizers.
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override = default;

    // --- Public Update API for Team Leader (SimulationController) ---

    /// Refreshes the waiting aircraft table with updated scheduler priority queue data
    void updateAircraftList(const std::vector<Aircraft>& aircraftList);

    /// Refreshes the runway status table and triggers visual updates on AirportView
    void updateRunwayList(const std::vector<Runway>& runwayList);

    /// Appends a new timestamped event to the live event log
    void addEventLogEntry(const QString& message, const QString& level = "INFO");

    /// Updates top-level simulation statistical counter cards
    void updateStatistics(int waiting, int landed, int departed, int emergencies, double avgWaitTime);

    /// Sets the status badge (e.g. "RUNNING", "PAUSED", "STOPPED")
    void setSimulationStatus(const QString& status);

    /// Exposes the airport graphical view (for Member 3 animation hooks)
    AirportView* getAirportView() const { return m_airportView; }

    /// Integration hook for Member 6 to insert the Heap/Graph Data Structure Widget
    void setDataStructuresWidget(QWidget* widget);

    /// Integration hook for Member 6 to insert the Advanced Analytics Widget
    void setStatisticsWidget(QWidget* widget);

    /// [MOCK / TEST ONLY] Preloads realistic airport test data to demo the GUI before backend integration
    void loadMockData();

signals:
    // --- Qt Signals for SimulationController Integration ---
    void startRequested();
    void pauseRequested();
    void resumeRequested();
    void speedChanged(double speed);
    void manualAircraftAdded(const Aircraft& aircraft);
    void simulationSetupRequested(int runwayCount, bool autoTraffic, bool autoEvents, double initialSpeed);

private slots:
    void onStartClicked();
    void onPauseClicked();
    void onResumeClicked();
    void onSpeedSelectionChanged(int index);
    void onOpenAddAircraftDialog();
    void onOpenSetupDialog();

private:
    void setupUi();
    void setupTopControlBar();
    void setupOperationsTab();
    void setupDataStructuresTab();
    void setupStatisticsTab();
    void applyDarkTheme();

    // Central Tab Container
    QTabWidget* m_tabWidget;
    QWidget*    m_operationsTab;
    QWidget*    m_dsTab;
    QWidget*    m_statsTab;

    // Top Bar Widgets
    QLabel*      m_statusBadge;
    QPushButton* m_startButton;
    QPushButton* m_pauseButton;
    QPushButton* m_resumeButton;
    QComboBox*   m_speedCombo;
    QPushButton* m_setupButton;
    QPushButton* m_addAircraftButton;

    // Operations Page Subcomponents
    AirportView*  m_airportView;
    QTableWidget* m_aircraftTable;
    QTableWidget* m_runwayTable;
    QTextEdit*    m_eventLogText;

    // Statistics Metric Cards
    QLabel* m_statWaitingVal;
    QLabel* m_statLandedVal;
    QLabel* m_statDepartedVal;
    QLabel* m_statEmergenciesVal;
    QLabel* m_statAvgWaitVal;

    // Placeholders for Member 6
    QWidget* m_dsPlaceholderWidget;
    QWidget* m_statsPlaceholderWidget;
};
