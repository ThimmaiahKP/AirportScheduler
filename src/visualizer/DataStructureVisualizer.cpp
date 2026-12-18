
#include "DataStructureVisualizer.h"

#include <QBrush>
#include <QColor>
#include <QFont>
#include <QFrame>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QGraphicsView>
#include <QLabel>
#include <QLayout>
#include <QLayoutItem>
#include <QPainter>
#include <QPen>
#include <QPointF>
#include <QRectF>
#include <QScrollArea>
#include <QTabWidget>
#include <QTextDocument>
#include <QTextOption>
#include <QVBoxLayout>
#include <QWidget>
#include <QString>

#include <algorithm>
#include <cstddef>
#include <vector>

// ======================================================
// CONSTRUCTOR
// ======================================================

DataStructureVisualizer::DataStructureVisualizer(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
}

// ======================================================
// BUILD THE MAIN INTERFACE
// ======================================================

void DataStructureVisualizer::buildUi()
{
    setObjectName("dataStructureVisualizer");
    setMinimumSize(700, 500);

    // Widget-level styling only.
    // This does not change the application's global stylesheet.
    setStyleSheet(R"(
        QWidget#dataStructureVisualizer {
            background-color: #111827;
            color: #E5E7EB;
        }

        QLabel {
            color: #E5E7EB;
            padding: 4px;
        }

        QLabel#visualizerHeader {
            color: #F9FAFB;
            font-size: 20px;
            font-weight: bold;
            padding: 8px;
        }

        QLabel#visualizerDescription {
            color: #9CA3AF;
            font-size: 12px;
        }

        QTabWidget::pane {
            border: 1px solid #374151;
            border-radius: 6px;
            background-color: #111827;
        }

        QTabBar::tab {
            background-color: #1F2937;
            color: #D1D5DB;
            padding: 10px 16px;
            margin-right: 3px;
            border-top-left-radius: 5px;
            border-top-right-radius: 5px;
        }

        QTabBar::tab:selected {
            background-color: #2563EB;
            color: white;
        }

        QGraphicsView {
            background-color: #0B1220;
            border: 1px solid #374151;
            border-radius: 6px;
        }

        QScrollArea {
            background-color: #111827;
            border: none;
        }

        QLabel#visualizerStatus {
            color: #9CA3AF;
            font-size: 11px;
        }
    )");

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(10);

    QLabel *header = new QLabel(
        tr("AIRPORT DATA STRUCTURE VISUALIZER"), this
        );
    header->setObjectName("visualizerHeader");
    mainLayout->addWidget(header);

    QLabel *description = new QLabel(
        tr("Live display of data supplied by the airport simulation"),
        this
        );
    description->setObjectName("visualizerDescription");
    mainLayout->addWidget(description);

    // Main tab widget.
    m_tabs = new QTabWidget(this);
    mainLayout->addWidget(m_tabs, 1);

    // --------------------------------------------------
    // TAB 1: PRIORITY QUEUE / HEAP
    // --------------------------------------------------

    m_heapTab = new QWidget(m_tabs);

    QVBoxLayout *heapLayout = new QVBoxLayout(m_heapTab);
    heapLayout->setContentsMargins(10, 10, 10, 10);
    heapLayout->setSpacing(8);

    QLabel *heapDescription = new QLabel(
        tr("Aircraft priority heap supplied by the scheduler."),
        m_heapTab
        );
    heapDescription->setObjectName("visualizerDescription");
    heapLayout->addWidget(heapDescription);

    m_heapView = new QGraphicsView(m_heapTab);
    m_heapScene = new QGraphicsScene(m_heapView);
    m_heapView->setScene(m_heapScene);

    m_heapView->setRenderHint(QPainter::Antialiasing, true);
    m_heapView->setAlignment(Qt::AlignCenter);
    m_heapView->setMinimumHeight(350);

    m_heapScene->setSceneRect(0, 0, 1000, 600);

    heapLayout->addWidget(m_heapView, 1);

    m_heapStatusLabel = new QLabel(
        tr("No heap snapshot received yet."), m_heapTab
        );
    m_heapStatusLabel->setObjectName("visualizerStatus");
    heapLayout->addWidget(m_heapStatusLabel);

    m_tabs->addTab(m_heapTab, tr("Priority Queue / Heap"));

    // --------------------------------------------------
    // TAB 2: AIRPORT GRAPH
    // --------------------------------------------------

    m_graphTab = new QWidget(m_tabs);

    QVBoxLayout *graphLayout = new QVBoxLayout(m_graphTab);
    graphLayout->setContentsMargins(10, 10, 10, 10);
    graphLayout->setSpacing(8);

    QLabel *graphDescription = new QLabel(
        tr("Airport graph: nodes, connections, weights and routes."),
        m_graphTab
        );
    graphDescription->setObjectName("visualizerDescription");
    graphLayout->addWidget(graphDescription);

    m_graphView = new QGraphicsView(m_graphTab);
    m_graphScene = new QGraphicsScene(m_graphView);
    m_graphView->setScene(m_graphScene);

    m_graphView->setRenderHint(QPainter::Antialiasing, true);
    m_graphView->setAlignment(Qt::AlignCenter);
    m_graphView->setMinimumHeight(350);

    m_graphScene->setSceneRect(0, 0, 1000, 600);

    // The graph uses supplied visual coordinates.
    // Keep normal zoom instead of scaling the graph excessively.
    m_graphView->resetTransform();

    graphLayout->addWidget(m_graphView, 1);

    m_graphStatusLabel = new QLabel(
        tr("No graph snapshot received yet."), m_graphTab
        );
    m_graphStatusLabel->setObjectName("visualizerStatus");
    graphLayout->addWidget(m_graphStatusLabel);

    m_tabs->addTab(m_graphTab, tr("Airport Graph"));

    // --------------------------------------------------
    // TAB 3: QUEUE
    // --------------------------------------------------

    m_queueTab = new QWidget(m_tabs);

    QVBoxLayout *queueLayout = new QVBoxLayout(m_queueTab);
    queueLayout->setContentsMargins(10, 10, 10, 10);
    queueLayout->setSpacing(8);

    QLabel *queueDescription = new QLabel(
        tr("Ordered queue snapshot: FRONT to REAR."),
        m_queueTab
        );
    queueDescription->setObjectName("visualizerDescription");
    queueLayout->addWidget(queueDescription);

    QScrollArea *queueScroll = new QScrollArea(m_queueTab);
    queueScroll->setWidgetResizable(true);
    queueScroll->setFrameShape(QFrame::NoFrame);

    m_queueItemsContainer = new QWidget(queueScroll);

    m_queueItemsLayout = new QVBoxLayout(m_queueItemsContainer);
    m_queueItemsLayout->setContentsMargins(8, 8, 8, 8);
    m_queueItemsLayout->setSpacing(8);
    m_queueItemsLayout->setAlignment(Qt::AlignTop);

    queueScroll->setWidget(m_queueItemsContainer);
    queueLayout->addWidget(queueScroll, 1);

    m_queueStatusLabel = new QLabel(
        tr("No queue snapshot received yet."), m_queueTab
        );
    m_queueStatusLabel->setObjectName("visualizerStatus");
    queueLayout->addWidget(m_queueStatusLabel);

    m_tabs->addTab(m_queueTab, tr("Queue"));

    // --------------------------------------------------
    // TAB 4: AIRCRAFT LOOKUP
    // --------------------------------------------------

    m_hashTab = new QWidget(m_tabs);

    QVBoxLayout *hashLayout = new QVBoxLayout(m_hashTab);
    hashLayout->setContentsMargins(10, 10, 10, 10);
    hashLayout->setSpacing(8);

    QLabel *hashDescription = new QLabel(
        tr("Aircraft lookup snapshot: Flight ID and description. "
           "This is not the internal STL unordered_map bucket layout."),
        m_hashTab
        );
    hashDescription->setObjectName("visualizerDescription");
    hashDescription->setWordWrap(true);
    hashLayout->addWidget(hashDescription);

    QScrollArea *hashScroll = new QScrollArea(m_hashTab);
    hashScroll->setWidgetResizable(true);
    hashScroll->setFrameShape(QFrame::NoFrame);

    m_hashItemsContainer = new QWidget(hashScroll);

    m_hashItemsLayout = new QVBoxLayout(m_hashItemsContainer);
    m_hashItemsLayout->setContentsMargins(8, 8, 8, 8);
    m_hashItemsLayout->setSpacing(8);
    m_hashItemsLayout->setAlignment(Qt::AlignTop);

    hashScroll->setWidget(m_hashItemsContainer);
    hashLayout->addWidget(hashScroll, 1);

    m_hashStatusLabel = new QLabel(
        tr("No aircraft lookup snapshot received yet."), m_hashTab
        );
    m_hashStatusLabel->setObjectName("visualizerStatus");
    hashLayout->addWidget(m_hashStatusLabel);

    m_tabs->addTab(m_hashTab, tr("Aircraft Lookup"));

    // Display empty states until real or test snapshots arrive.
    drawHeap();
    drawGraph();
    rebuildQueueView();
    rebuildHashView();
}

// ======================================================
// PUBLIC UPDATE METHODS
// ======================================================

void DataStructureVisualizer::updateHeap(
    const std::vector<VisualizerData::HeapEntry>& entries)
{
    m_heapEntries = entries;
    drawHeap();
}

void DataStructureVisualizer::updateGraph(
    const std::vector<VisualizerData::GraphNode>& nodes,
    const std::vector<VisualizerData::GraphEdge>& edges,
    const std::vector<std::string>& activePath)
{
    m_graphNodes = nodes;
    m_graphEdges = edges;
    m_activePath = activePath;

    drawGraph();
}

void DataStructureVisualizer::updateQueue(
    const std::vector<std::string>& orderedFlightIds)
{
    m_queueEntries = orderedFlightIds;
    rebuildQueueView();
}

void DataStructureVisualizer::updateHashView(
    const std::vector<VisualizerData::LookupEntry>& entries)
{
    m_lookupEntries = entries;
    rebuildHashView();
}

// ======================================================
// HEAP VISUALIZATION
// ======================================================

void DataStructureVisualizer::drawHeap()
{
    m_heapScene->clear();

    const std::size_t entryCount = m_heapEntries.size();

    if (entryCount == 0)
    {
        m_heapScene->setSceneRect(0, 0, 1000, 600);

        QGraphicsTextItem *message = m_heapScene->addText(
            tr("Waiting for heap snapshot...")
            );

        message->setDefaultTextColor(QColor("#9CA3AF"));
        message->setFont(QFont("Segoe UI", 15));
        message->setPos(330, 280);

        m_heapStatusLabel->setText(
            tr("No heap entries to display.")
            );
        return;
    }

    const qreal nodeWidth = 148.0;
    const qreal nodeHeight = 72.0;
    const qreal topMargin = 35.0;
    const qreal verticalGap = 130.0;

    // Calculate the last level and the number of positions
    // available on that level.
    std::size_t depth = 0;
    std::size_t levelStart = 0;
    std::size_t slotsOnLevel = 1;

    while (levelStart + slotsOnLevel < entryCount)
    {
        levelStart += slotsOnLevel;
        slotsOnLevel *= 2;
        ++depth;
    }

    const std::size_t widestLevelSlots = slotsOnLevel;

    const qreal sceneWidth = std::max(
        1000.0,
        static_cast<qreal>(widestLevelSlots) * 170.0
        );

    const qreal sceneHeight = std::max(
        600.0,
        topMargin
            + static_cast<qreal>(depth) * verticalGap
            + nodeHeight
            + 50.0
        );

    m_heapScene->setSceneRect(
        QRectF(0, 0, sceneWidth, sceneHeight)
        );

    // Calculate the center of every node before drawing.
    std::vector<QPointF> nodeCenters(entryCount);

    levelStart = 0;
    slotsOnLevel = 1;
    std::size_t level = 0;

    while (levelStart < entryCount)
    {
        const std::size_t entriesOnLevel = std::min(
            slotsOnLevel,
            entryCount - levelStart
            );

        for (std::size_t column = 0;
             column < entriesOnLevel;
             ++column)
        {
            const std::size_t index = levelStart + column;

            const qreal centerX =
                (static_cast<qreal>(column) + 0.5)
                * sceneWidth
                / static_cast<qreal>(slotsOnLevel);

            const qreal centerY =
                topMargin
                + static_cast<qreal>(level) * verticalGap
                + nodeHeight / 2.0;

            nodeCenters[index] = QPointF(centerX, centerY);
        }

        levelStart += slotsOnLevel;

        if (levelStart >= entryCount)
        {
            break;
        }

        slotsOnLevel *= 2;
        ++level;
    }

    // Draw the parent-child connections first.
    const QPen edgePen(QColor("#64748B"), 2.0);

    for (std::size_t i = 1; i < entryCount; ++i)
    {
        const std::size_t parentIndex = (i - 1) / 2;

        const QPointF parent = nodeCenters[parentIndex];
        const QPointF child = nodeCenters[i];

        m_heapScene->addLine(
            parent.x(),
            parent.y() + nodeHeight / 2.0,
            child.x(),
            child.y() - nodeHeight / 2.0,
            edgePen
            );
    }

    // Draw the heap nodes and their labels.
    for (std::size_t i = 0; i < entryCount; ++i)
    {
        const VisualizerData::HeapEntry& entry = m_heapEntries[i];
        const QPointF center = nodeCenters[i];

        const QRectF nodeRect(
            center.x() - nodeWidth / 2.0,
            center.y() - nodeHeight / 2.0,
            nodeWidth,
            nodeHeight
            );

        QColor borderColor("#38BDF8");
        QColor fillColor("#172554");
        QColor textColor("#F9FAFB");

        if (entry.emergency)
        {
            borderColor = QColor("#FB923C");
            fillColor = QColor("#431407");
            textColor = QColor("#FED7AA");
        }

        m_heapScene->addRect(
            nodeRect,
            QPen(borderColor, 2.0),
            QBrush(fillColor)
            );

        QString nodeText =
            QString::fromStdString(entry.flightId)
            + "\nPriority: "
            + QString::number(entry.priorityScore)
            + "\n";

        if (entry.emergency)
        {
            nodeText += tr("EMERGENCY");
        }
        else
        {
            nodeText += QString::fromStdString(entry.operation);
        }

        QGraphicsTextItem *textItem = m_heapScene->addText(
            nodeText,
            QFont("Segoe UI", 9, QFont::DemiBold)
            );

        textItem->setDefaultTextColor(textColor);

        textItem->document()->setDefaultTextOption(
            QTextOption(Qt::AlignCenter)
            );

        textItem->setTextWidth(nodeWidth - 10.0);

        textItem->setPos(
            nodeRect.x() + 5.0,
            nodeRect.y() + 5.0
            );
    }

    m_heapStatusLabel->setText(
        tr("Heap entries: %1 | Array order preserved | "
           "Emergency entries highlighted")
            .arg(static_cast<qulonglong>(entryCount))
        );
}

// ======================================================
// AIRPORT GRAPH VISUALIZATION
// ======================================================


void DataStructureVisualizer::drawGraph()
{
    m_graphScene->clear();

    if (m_graphNodes.empty())
    {
        m_graphScene->setSceneRect(0, 0, 1000, 600);
        m_graphView->resetTransform();

        QGraphicsTextItem *message = m_graphScene->addText(
            tr("Waiting for airport graph data...")
            );

        message->setDefaultTextColor(QColor("#9CA3AF"));
        message->setFont(QFont("Segoe UI", 15));
        message->setPos(300, 280);

        m_graphStatusLabel->setText(
            tr("No graph nodes to display.")
            );
        return;
    }

    const qreal nodeWidth = 160.0;
    const qreal nodeHeight = 82.0;

    std::size_t displayedEdges = 0;
    std::size_t highlightedEdges = 0;

    // Draw connections before nodes so the node boxes
    // appear above the connecting lines.
    for (const VisualizerData::GraphEdge& edge : m_graphEdges)
    {
        QPointF from;
        QPointF to;

        bool foundFrom = false;
        bool foundTo = false;

        // Find the starting node.
        for (const VisualizerData::GraphNode& node : m_graphNodes)
        {
            if (node.id == edge.fromNodeId)
            {
                from = QPointF(node.x, node.y);
                foundFrom = true;
                break;
            }
        }

        // Find the destination node.
        for (const VisualizerData::GraphNode& node : m_graphNodes)
        {
            if (node.id == edge.toNodeId)
            {
                to = QPointF(node.x, node.y);
                foundTo = true;
                break;
            }
        }

        // Skip edges referencing nodes that do not exist.
        if (!foundFrom || !foundTo)
        {
            continue;
        }

        // An edge belongs to the active path when its
        // endpoints are consecutive IDs in the supplied path.
        // Accept either orientation for drawing purposes.
        bool isActiveEdge = false;

        for (std::size_t i = 0;
             i + 1 < m_activePath.size();
             ++i)
        {
            const std::string& pathStart = m_activePath[i];
            const std::string& pathEnd = m_activePath[i + 1];

            if ((edge.fromNodeId == pathStart
                 && edge.toNodeId == pathEnd)
                ||
                (edge.fromNodeId == pathEnd
                 && edge.toNodeId == pathStart))
            {
                isActiveEdge = true;
                break;
            }
        }

        // Active route connections are thicker and green.
        QPen edgePen(
            isActiveEdge ? QColor("#4ADE80") : QColor("#64748B"),
            isActiveEdge ? 5.0 : 2.5
            );

        m_graphScene->addLine(
            from.x(), from.y(),
            to.x(), to.y(),
            edgePen
            );

        // Show the weight supplied by the graph module.
        QGraphicsTextItem *weightLabel = m_graphScene->addText(
            QString::number(edge.weight, 'g', 4),
            QFont("Segoe UI", 10, QFont::DemiBold)
            );

        weightLabel->setDefaultTextColor(
            isActiveEdge
                ? QColor("#86EFAC")
                : QColor("#CBD5E1")
            );

        weightLabel->setPos(
            (from.x() + to.x()) / 2.0 - 12.0,
            (from.y() + to.y()) / 2.0 - 24.0
            );

        ++displayedEdges;

        if (isActiveEdge)
        {
            ++highlightedEdges;
        }
    }

    // Draw airport nodes.
    for (const VisualizerData::GraphNode& node : m_graphNodes)
    {
        const QPointF center(node.x, node.y);

        const QRectF nodeRect(
            center.x() - nodeWidth / 2.0,
            center.y() - nodeHeight / 2.0,
            nodeWidth,
            nodeHeight
            );

        // Highlight nodes whose IDs appear in the active path.
        const bool isActiveNode =
            std::find(
                m_activePath.begin(),
                m_activePath.end(),
                node.id
                ) != m_activePath.end();

        const QColor nodeBorder = isActiveNode
                                      ? QColor("#4ADE80")
                                      : QColor("#38BDF8");

        const QColor nodeFill = isActiveNode
                                    ? QColor("#052E16")
                                    : QColor("#172554");

        const QColor nodeTextColor = isActiveNode
                                         ? QColor("#DCFCE7")
                                         : QColor("#F9FAFB");

        m_graphScene->addRect(
            nodeRect,
            QPen(nodeBorder, isActiveNode ? 3.0 : 2.0),
            QBrush(nodeFill)
            );

        const QString label = node.label.empty()
                                  ? QString::fromStdString(node.id)
                                  : QString::fromStdString(node.label);

        QString nodeText =
            label + "\nID: " + QString::fromStdString(node.id);

        if (!node.type.empty())
        {
            nodeText += "\n" + QString::fromStdString(node.type);
        }

        QGraphicsTextItem *textItem = m_graphScene->addText(
            nodeText,
            QFont("Segoe UI", 9, QFont::DemiBold)
            );

        textItem->setDefaultTextColor(nodeTextColor);

        textItem->document()->setDefaultTextOption(
            QTextOption(Qt::AlignCenter)
            );

        textItem->setTextWidth(nodeWidth - 10.0);

        textItem->setPos(
            nodeRect.x() + 5.0,
            nodeRect.y() + 5.0
            );
    }

    // Fit the canvas bounds without applying an extra zoom transform.
    const QRectF bounds = m_graphScene->itemsBoundingRect()
                              .adjusted(-50.0, -50.0, 50.0, 50.0);

    m_graphScene->setSceneRect(bounds);
    m_graphView->resetTransform();
    m_graphView->centerOn(bounds.center());

    m_graphStatusLabel->setText(
        tr("Nodes: %1 | Edges: %2 | Active edges: %3")
            .arg(static_cast<qulonglong>(m_graphNodes.size()))
            .arg(static_cast<qulonglong>(displayedEdges))
            .arg(static_cast<qulonglong>(highlightedEdges))
        );
}
void DataStructureVisualizer::rebuildQueueView()
{
    // Remove the previous queue display.
    clearLayout(m_queueItemsLayout);

    // FRONT marker.
    QLabel *frontLabel = new QLabel(
        tr("FRONT"), m_queueItemsContainer
        );

    frontLabel->setAlignment(Qt::AlignCenter);
    frontLabel->setStyleSheet(
        "QLabel {"
        " background-color: #14532D;"
        " color: #DCFCE7;"
        " border: 2px solid #4ADE80;"
        " border-radius: 8px;"
        " padding: 10px;"
        " font-size: 14px;"
        " font-weight: bold;"
        "}"
        );

    m_queueItemsLayout->addWidget(frontLabel);

    if (m_queueEntries.empty())
    {
        QLabel *emptyLabel = new QLabel(
            tr("Queue is empty."), m_queueItemsContainer
            );

        emptyLabel->setAlignment(Qt::AlignCenter);
        emptyLabel->setStyleSheet(
            "QLabel {"
            " color: #9CA3AF;"
            " padding: 14px;"
            "}"
            );

        m_queueItemsLayout->addWidget(emptyLabel);
    }
    else
    {
        // Display entries in exactly the order supplied.
        for (const std::string& flightId : m_queueEntries)
        {
            QLabel *arrowLabel = new QLabel(
                QString::fromUtf8("\xE2\x86\x93"),
                m_queueItemsContainer
                );

            arrowLabel->setAlignment(Qt::AlignCenter);
            arrowLabel->setStyleSheet(
                "QLabel { color: #64748B; font-size: 20px; }"
                );

            m_queueItemsLayout->addWidget(arrowLabel);

            QLabel *flightLabel = new QLabel(
                QString::fromStdString(flightId),
                m_queueItemsContainer
                );

            flightLabel->setAlignment(Qt::AlignCenter);
            flightLabel->setMinimumHeight(45);
            flightLabel->setStyleSheet(
                "QLabel {"
                " background-color: #172554;"
                " color: #F9FAFB;"
                " border: 2px solid #38BDF8;"
                " border-radius: 8px;"
                " padding: 8px;"
                " font-size: 14px;"
                " font-weight: bold;"
                "}"
                );

            m_queueItemsLayout->addWidget(flightLabel);
        }

        QLabel *lastArrow = new QLabel(
            QString::fromUtf8("\xE2\x86\x93"),
            m_queueItemsContainer
            );

        lastArrow->setAlignment(Qt::AlignCenter);
        lastArrow->setStyleSheet(
            "QLabel { color: #64748B; font-size: 20px; }"
            );

        m_queueItemsLayout->addWidget(lastArrow);
    }

    // REAR marker.
    QLabel *rearLabel = new QLabel(
        tr("REAR"), m_queueItemsContainer
        );

    rearLabel->setAlignment(Qt::AlignCenter);
    rearLabel->setStyleSheet(
        "QLabel {"
        " background-color: #431407;"
        " color: #FED7AA;"
        " border: 2px solid #FB923C;"
        " border-radius: 8px;"
        " padding: 10px;"
        " font-size: 14px;"
        " font-weight: bold;"
        "}"
        );

    m_queueItemsLayout->addWidget(rearLabel);

    m_queueStatusLabel->setText(
        tr("Queue entries: %1 | FRONT at top, REAR at bottom")
            .arg(static_cast<qulonglong>(m_queueEntries.size()))
        );
}


void DataStructureVisualizer::rebuildHashView()
{
    // Remove cards from the previous lookup snapshot.
    clearLayout(m_hashItemsLayout);

    // Explain what this tab represents.
    QLabel *heading = new QLabel(
        tr("AIRCRAFT LOOKUP SNAPSHOT"), m_hashItemsContainer
        );

    heading->setWordWrap(true);
    heading->setStyleSheet(
        "QLabel {"
        " color: #93C5FD;"
        " font-size: 16px;"
        " font-weight: bold;"
        " padding: 8px;"
        "}"
        );

    m_hashItemsLayout->addWidget(heading);

    QLabel *explanation = new QLabel(
        tr("Flight ID is the lookup key. The description is "
           "the supplied display value. This view does not "
           "represent the internal STL unordered_map buckets."),
        m_hashItemsContainer
        );

    explanation->setWordWrap(true);
    explanation->setStyleSheet(
        "QLabel {"
        " color: #9CA3AF;"
        " padding: 6px;"
        "}"
        );

    m_hashItemsLayout->addWidget(explanation);

    if (m_lookupEntries.empty())
    {
        QLabel *emptyLabel = new QLabel(
            tr("No lookup records supplied."),
            m_hashItemsContainer
            );

        emptyLabel->setWordWrap(true);
        emptyLabel->setStyleSheet(
            "QLabel {"
            " color: #D1D5DB;"
            " background-color: #1F2937;"
            " border-radius: 6px;"
            " padding: 12px;"
            "}"
            );

        m_hashItemsLayout->addWidget(emptyLabel);

        m_hashStatusLabel->setText(
            tr("Lookup records: 0")
            );

        return;
    }

    // Display each supplied lookup record.
    // Do not calculate fake bucket numbers.
    for (const VisualizerData::LookupEntry& entry : m_lookupEntries)
    {
        QString flightId = QString::fromStdString(entry.flightId);
        QString description =
            QString::fromStdString(entry.description);

        if (flightId.isEmpty())
        {
            flightId = tr("(empty key)");
        }

        if (description.isEmpty())
        {
            description = tr("(no description supplied)");
        }

        QLabel *card = new QLabel(m_hashItemsContainer);

        card->setWordWrap(true);
        card->setText(
            tr("FLIGHT ID (KEY): %1\n"
               "VALUE: %2")
                .arg(flightId, description)
            );

        card->setStyleSheet(
            "QLabel {"
            " background-color: #172554;"
            " color: #F9FAFB;"
            " border: 1px solid #38BDF8;"
            " border-radius: 8px;"
            " padding: 12px;"
            " font-size: 13px;"
            "}"
            );

        m_hashItemsLayout->addWidget(card);
    }

    m_hashStatusLabel->setText(
        tr("Lookup records: %1 | Display snapshot only")
            .arg(static_cast<qulonglong>(m_lookupEntries.size()))
        );
}

void DataStructureVisualizer::clearLayout(QLayout *layout)
{
    if (layout == nullptr)
    {
        return;
    }

    QLayoutItem *item = nullptr;

    while ((item = layout->takeAt(0)) != nullptr)
    {
        if (QWidget *widget = item->widget())
        {
            delete widget;
        }
        else if (QLayout *childLayout = item->layout())
        {
            clearLayout(childLayout);
        }

        delete item;
    }
}
