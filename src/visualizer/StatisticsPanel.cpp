
#include "StatisticsPanel.h"

#include <QColor>
#include <QFont>
#include <QFrame>
#include <QGridLayout>
#include <QLabel>
#include <QProgressBar>
#include <QVBoxLayout>
#include <QtMath>

#include <algorithm>

// ======================================================
// CONSTRUCTOR
// ======================================================

StatisticsPanel::StatisticsPanel(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
}

// ======================================================
// CREATE ONE STATISTICS CARD
// ======================================================

QFrame *StatisticsPanel::createStatCard(
    const QString& title,
    QLabel *&valueLabel,
    bool showProgressBar)
{
    QFrame *card = new QFrame(this);

    card->setObjectName("statisticsCard");
    card->setFrameShape(QFrame::StyledPanel);

    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(14, 12, 14, 12);
    cardLayout->setSpacing(8);

    QLabel *titleLabel = new QLabel(title, card);
    titleLabel->setObjectName("statTitle");
    titleLabel->setWordWrap(true);

    cardLayout->addWidget(titleLabel);

    valueLabel = new QLabel(QString::fromUtf8("\xE2\x80\x94"), card);
    valueLabel->setObjectName("statValue");
    valueLabel->setMinimumHeight(36);

    cardLayout->addWidget(valueLabel);

    // Only the runway-utilization card needs a progress bar.
    if (showProgressBar)
    {
        m_runwayUtilizationBar = new QProgressBar(card);

        m_runwayUtilizationBar->setObjectName(
            "runwayUtilizationBar"
        );

        m_runwayUtilizationBar->setRange(0, 100);
        m_runwayUtilizationBar->setValue(0);
        m_runwayUtilizationBar->setTextVisible(false);
        m_runwayUtilizationBar->setFixedHeight(10);

        cardLayout->addWidget(m_runwayUtilizationBar);
    }

    card->setMinimumHeight(showProgressBar ? 125 : 105);

    return card;
}

// ======================================================
// BUILD THE STATISTICS PANEL
// ======================================================

void StatisticsPanel::buildUi()
{
    setObjectName("statisticsPanel");
    setMinimumSize(600, 500);

    // Style only this panel and its child widgets.
    // The application's global stylesheet is not changed.
    setStyleSheet(R"(
        QWidget#statisticsPanel {
            background-color: #111827;
            color: #E5E7EB;
        }

        QLabel#statisticsHeader {
            color: #F9FAFB;
            font-size: 21px;
            font-weight: bold;
            padding: 6px;
        }

        QLabel#statisticsDescription {
            color: #9CA3AF;
            font-size: 12px;
            padding: 4px 6px;
        }

        QFrame#statisticsCard {
            background-color: #172554;
            border: 1px solid #374151;
            border-radius: 10px;
        }

        QLabel#statTitle {
            color: #93C5FD;
            font-size: 12px;
            font-weight: bold;
            border: none;
            background: transparent;
        }

        QLabel#statValue {
            color: #F9FAFB;
            font-size: 23px;
            font-weight: bold;
            border: none;
            background: transparent;
        }

        QProgressBar#runwayUtilizationBar {
            background-color: #0B1220;
            border: 1px solid #374151;
            border-radius: 4px;
        }

        QProgressBar#runwayUtilizationBar::chunk {
            background-color: #38BDF8;
            border-radius: 3px;
        }
    )");

    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    mainLayout->setContentsMargins(14, 14, 14, 14);
    mainLayout->setSpacing(10);

    // Panel heading.
    QLabel *heading = new QLabel(
        tr("AIRPORT SIMULATION STATISTICS"), this
    );

    heading->setObjectName("statisticsHeader");
    mainLayout->addWidget(heading);

    QLabel *description = new QLabel(
        tr("Current simulation metrics supplied by the controller."),
        this
    );

    description->setObjectName("statisticsDescription");
    description->setWordWrap(true);

    mainLayout->addWidget(description);

    // Arrange eight cards in two columns.
    QGridLayout *cardsLayout = new QGridLayout();

    cardsLayout->setSpacing(12);
    cardsLayout->setColumnStretch(0, 1);
    cardsLayout->setColumnStretch(1, 1);

    // Row 1.
    cardsLayout->addWidget(
        createStatCard(
            tr("Waiting Aircraft"),
            m_waitingValueLabel
        ),
        0, 0
    );

    cardsLayout->addWidget(
        createStatCard(
            tr("Total Landed"),
            m_landedValueLabel
        ),
        0, 1
    );

    // Row 2.
    cardsLayout->addWidget(
        createStatCard(
            tr("Total Departed"),
            m_departedValueLabel
        ),
        1, 0
    );

    cardsLayout->addWidget(
        createStatCard(
            tr("Emergencies Handled"),
            m_emergenciesValueLabel
        ),
        1, 1
    );

    // Row 3.
    cardsLayout->addWidget(
        createStatCard(
            tr("Average Waiting Time"),
            m_averageWaitingValueLabel
        ),
        2, 0
    );

    cardsLayout->addWidget(
        createStatCard(
            tr("Runway Utilization"),
            m_runwayUtilizationValueLabel,
            true
        ),
        2, 1
    );

    // Row 4.
    cardsLayout->addWidget(
        createStatCard(
            tr("Total Processed Aircraft"),
            m_totalProcessedValueLabel
        ),
        3, 0
    );

    cardsLayout->addWidget(
        createStatCard(
            tr("Active Runways"),
            m_activeRunwaysValueLabel
        ),
        3, 1
    );

    mainLayout->addLayout(cardsLayout, 1);
}

// ======================================================
// UPDATE STATISTICS
// ======================================================

void StatisticsPanel::updateStatistics(
    const VisualizerStats::StatisticsSnapshot& snapshot)
{
    m_waitingValueLabel->setText(
        QString::number(snapshot.currentWaitingAircraft)
    );

    m_landedValueLabel->setText(
        QString::number(snapshot.totalLanded)
    );

    m_departedValueLabel->setText(
        QString::number(snapshot.totalDeparted)
    );

    m_emergenciesValueLabel->setText(
        QString::number(snapshot.emergenciesHandled)
    );

    m_averageWaitingValueLabel->setText(
        QString("%1 min").arg(
            snapshot.averageWaitingTimeMinutes,
            0,
            'f',
            1
        )
    );

    // Runway utilization is expected to be a percentage.
    // Clamp the visual display to the supported 0–100 range.
    const double utilization = std::clamp(
        snapshot.runwayUtilizationPercent,
        0.0,
        100.0
    );

    m_runwayUtilizationValueLabel->setText(
        QString("%1%").arg(utilization, 0, 'f', 1)
    );

    m_runwayUtilizationBar->setValue(
        qRound(utilization)
    );

    m_totalProcessedValueLabel->setText(
        QString::number(snapshot.totalProcessedAircraft)
    );

    m_activeRunwaysValueLabel->setText(
        QString::number(snapshot.activeRunways)
    );
}
