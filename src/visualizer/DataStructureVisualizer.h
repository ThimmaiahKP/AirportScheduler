
#pragma once

#include <QWidget>

#include <string>
#include <vector>

// Forward declarations of Qt classes.
// Their full definitions will be included in the .cpp file.
class QGraphicsScene;
class QGraphicsView;
class QLabel;
class QLayout;
class QTabWidget;
class QVBoxLayout;

// These are display-only data types.
// They do not implement any airport algorithms.
namespace VisualizerData
{
    struct HeapEntry
    {
        std::string flightId;
        int priorityScore = 0;
        bool emergency = false;
        std::string operation = "Unknown";
    };

    struct GraphNode
    {
        std::string id;
        std::string label;
        std::string type = "Location";

        double x = 0.0;
        double y = 0.0;
    };

    struct GraphEdge
    {
        std::string fromNodeId;
        std::string toNodeId;
        double weight = 1.0;
    };

    struct LookupEntry
    {
        std::string flightId;
        std::string description;
    };
}

class DataStructureVisualizer : public QWidget
{
public:
    explicit DataStructureVisualizer(QWidget *parent = nullptr);

    // Displays a heap snapshot in its supplied array order.
    void updateHeap(
        const std::vector<VisualizerData::HeapEntry>& entries
    );

    // Displays airport graph data and highlights the supplied path.
    void updateGraph(
        const std::vector<VisualizerData::GraphNode>& nodes,
        const std::vector<VisualizerData::GraphEdge>& edges,
        const std::vector<std::string>& activePath = {}
    );

    // Displays an ordered queue snapshot from FRONT to REAR.
    void updateQueue(
        const std::vector<std::string>& orderedFlightIds
    );

    // Displays an aircraft lookup snapshot.
    // This is not a claim about the STL unordered_map bucket layout.
    void updateHashView(
        const std::vector<VisualizerData::LookupEntry>& entries
    );

private:
    // Creates the tabs, layouts and graphical views.
    void buildUi();

    // Drawing and display helpers.
    void drawHeap();
    void drawGraph();
    void rebuildQueueView();
    void rebuildHashView();

    // Removes existing items from a layout before refreshing it.
    void clearLayout(QLayout *layout);

    // Main tab container.
    QTabWidget *m_tabs = nullptr;

    // Heap tab.
    QWidget *m_heapTab = nullptr;
    QGraphicsView *m_heapView = nullptr;
    QGraphicsScene *m_heapScene = nullptr;
    QLabel *m_heapStatusLabel = nullptr;

    // Graph tab.
    QWidget *m_graphTab = nullptr;
    QGraphicsView *m_graphView = nullptr;
    QGraphicsScene *m_graphScene = nullptr;
    QLabel *m_graphStatusLabel = nullptr;

    // Queue tab.
    QWidget *m_queueTab = nullptr;
    QWidget *m_queueItemsContainer = nullptr;
    QVBoxLayout *m_queueItemsLayout = nullptr;
    QLabel *m_queueStatusLabel = nullptr;

    // Aircraft lookup tab.
    QWidget *m_hashTab = nullptr;
    QWidget *m_hashItemsContainer = nullptr;
    QVBoxLayout *m_hashItemsLayout = nullptr;
    QLabel *m_hashStatusLabel = nullptr;

    // Stored display snapshots.
    // These are copies for visualization, not the real application state.
    std::vector<VisualizerData::HeapEntry> m_heapEntries;

    std::vector<VisualizerData::GraphNode> m_graphNodes;
    std::vector<VisualizerData::GraphEdge> m_graphEdges;
    std::vector<std::string> m_activePath;

    std::vector<std::string> m_queueEntries;
    std::vector<VisualizerData::LookupEntry> m_lookupEntries;
};
