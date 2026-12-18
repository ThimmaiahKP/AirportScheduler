#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <optional>

// Categorizes the functional role of a graph node in the airport layout
enum class NodeType {
    Gate,
    Taxiway,
    RunwayEntrance,
    RunwayExit,
    Runway
};

// Represents a location point on the airport grid
struct GraphNode {
    int id = -1;
    std::string name;
    NodeType type = NodeType::Taxiway;
    double x = 0.0;
    double y = 0.0;
};

// Represents a directed edge connecting two airport nodes
struct GraphEdge {
    int fromNodeId = -1;
    int toNodeId = -1;
    double weight = 1.0;
};

class AirportGraph {
public:
    AirportGraph() = default;
    ~AirportGraph() = default;

    // Node Management
    bool addNode(const GraphNode& node);
    bool addNode(int id, const std::string& name, NodeType type, double x, double y);
    bool hasNode(int id) const;
    std::optional<GraphNode> getNode(int id) const;
    int getNodeCount() const;

    // Edge Management
    // connects node 'fromId' to node 'toId'. If bidirectional is true, adds edge back from 'toId' to 'fromId'.
    bool addEdge(int fromId, int toId, double weight, bool bidirectional = true);
    bool hasEdge(int fromId, int toId) const;

    // Neighbor & Data Accessors (Used by PathFinder & Member 6 Visualizer)
    std::vector<GraphEdge> getNeighbors(int nodeId) const;
    std::vector<GraphNode> getAllNodes() const;
    std::vector<GraphEdge> getAllEdges() const;

    // Utility
    void clear();

private:
    std::unordered_map<int, GraphNode> m_nodes;
    std::unordered_map<int, std::vector<GraphEdge>> m_adjacencyList;
};