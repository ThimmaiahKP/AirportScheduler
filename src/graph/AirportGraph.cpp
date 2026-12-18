#include "AirportGraph.h"
#include <algorithm>

bool AirportGraph::addNode(const GraphNode& node) {
    if (node.id < 0) {
        return false; // Invalid node ID
    }
    // Prevent overwriting existing node
    if (m_nodes.find(node.id) != m_nodes.end()) {
        return false;
    }
    m_nodes[node.id] = node;
    // Initialize empty neighbor list for this node in the adjacency map
    m_adjacencyList[node.id] = std::vector<GraphEdge>();
    return true;
}

bool AirportGraph::addNode(int id, const std::string& name, NodeType type, double x, double y) {
    GraphNode node{id, name, type, x, y};
    return addNode(node);
}

bool AirportGraph::hasNode(int id) const {
    return m_nodes.find(id) != m_nodes.end();
}

std::optional<GraphNode> AirportGraph::getNode(int id) const {
    auto it = m_nodes.find(id);
    if (it != m_nodes.end()) {
        return it->second;
    }
    return std::nullopt;
}

int AirportGraph::getNodeCount() const {
    return static_cast<int>(m_nodes.size());
}

bool AirportGraph::addEdge(int fromId, int toId, double weight, bool bidirectional) {
    // Both nodes must exist before linking them
    if (!hasNode(fromId) || !hasNode(toId) || weight < 0.0) {
        return false;
    }

    // Add directed edge: fromId -> toId
    GraphEdge edgeForward{fromId, toId, weight};
    m_adjacencyList[fromId].push_back(edgeForward);

    // If bidirectional, add reverse edge: toId -> fromId
    if (bidirectional) {
        GraphEdge edgeBackward{toId, fromId, weight};
        m_adjacencyList[toId].push_back(edgeBackward);
    }

    return true;
}

bool AirportGraph::hasEdge(int fromId, int toId) const {
    auto it = m_adjacencyList.find(fromId);
    if (it == m_adjacencyList.end()) {
        return false;
    }
    for (const auto& edge : it->second) {
        if (edge.toNodeId == toId) {
            return true;
        }
    }
    return false;
}

std::vector<GraphEdge> AirportGraph::getNeighbors(int nodeId) const {
    auto it = m_adjacencyList.find(nodeId);
    if (it != m_adjacencyList.end()) {
        return it->second;
    }
    return {}; // Return empty vector if node has no edges or doesn't exist
}

std::vector<GraphNode> AirportGraph::getAllNodes() const {
    std::vector<GraphNode> nodesList;
    nodesList.reserve(m_nodes.size());
    for (const auto& pair : m_nodes) {
        nodesList.push_back(pair.second);
    }
    return nodesList;
}

std::vector<GraphEdge> AirportGraph::getAllEdges() const {
    std::vector<GraphEdge> allEdges;
    for (const auto& pair : m_adjacencyList) {
        for (const auto& edge : pair.second) {
            allEdges.push_back(edge);
        }
    }
    return allEdges;
}

void AirportGraph::clear() {
    m_nodes.clear();
    m_adjacencyList.clear();
}