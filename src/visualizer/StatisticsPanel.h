
#pragma once

#include <QWidget>
#include <QString>

class QFrame;
class QLabel;
class QProgressBar;

// Display-only snapshot supplied by the simulation controller.
// This is not another aircraft or runway model.
namespace VisualizerStats
{
    struct StatisticsSnapshot
    {
        int currentWaitingAircraft = 0;
        int totalLanded = 0;
        int totalDeparted = 0;
        int emergenciesHandled = 0;

        double averageWaitingTimeMinutes = 0.0;
        double runwayUtilizationPercent = 0.0;

        int totalProcessedAircraft = 0;
        int activeRunways = 0;
    };
}

class StatisticsPanel : public QWidget
{
public:
    explicit StatisticsPanel(QWidget *parent = nullptr);

    // Display a new statistics snapshot received from the
    // simulation controller or another authorized data source.
    void updateStatistics(
        const VisualizerStats::StatisticsSnapshot& snapshot
    );

private:
    // Creates the dashboard layout and statistic cards.
    void buildUi();

    // Creates one styled card and returns its value label
    // through the valueLabel reference.
    QFrame *createStatCard(
        const QString& title,
        QLabel *&valueLabel,
        bool showProgressBar = false
    );

    // Statistics value labels.
    QLabel *m_waitingValueLabel = nullptr;
    QLabel *m_landedValueLabel = nullptr;
    QLabel *m_departedValueLabel = nullptr;
    QLabel *m_emergenciesValueLabel = nullptr;
    QLabel *m_averageWaitingValueLabel = nullptr;
    QLabel *m_runwayUtilizationValueLabel = nullptr;
    QLabel *m_totalProcessedValueLabel = nullptr;
    QLabel *m_activeRunwaysValueLabel = nullptr;

    // Visual indicator for runway utilization.
    QProgressBar *m_runwayUtilizationBar = nullptr;
};
