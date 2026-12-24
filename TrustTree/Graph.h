#pragma once
#include <string>
#include <vector>

// ============================================================
// LocationGraph: Weighted Undirected Graph for TrustTree
// - Vertices (nodes) = real family places (Home, Market, Mall, etc.)
// - Edges (roads)    = connections between places with weight = km distance
// Implements three classic DSA algorithms from scratch:
//   1. Dijkstra's Shortest Path  (single source -> target)
//   2. Prim's MST                (grow cheapest tree from a start node)
//   3. Kruskal's MST             (sort edges + Union-Find to avoid loops)
// ============================================================

struct GraphNode {
    int id = 0;
    std::string name;
    double x = 0.5;     // normalized layout position (0..1) for the SVG map
    double y = 0.5;
};

struct GraphEdge {
    int from = 0;
    int to = 0;
    double weight = 0.0; // distance in kilometers (km)
};

struct PathResult {
    bool found = false;
    double totalDistance = 0.0;
    std::vector<std::string> path; // e.g., ["Home", "Market", "Bakery", "Mall"]
    int stepsExplored = 0;
};

struct MSTResult {
    bool connected = false;
    double totalDistance = 0.0;
    std::vector<GraphEdge> edges;
    std::vector<std::string> order; // readable list of connections
};

class LocationGraph {
    std::vector<GraphNode> nodes;
    std::vector<std::vector<GraphEdge>> adj; // Adjacency List: adj[u] = edges leaving node u

    int findIndex(const std::string& name) const;
    static std::string normalize(const std::string& name);

public:
    // Ensures 'name' exists as a vertex and returns its index
    int addOrGetNode(const std::string& name, double x = -1.0, double y = -1.0);

    // Adds an undirected road between two locations (updates weight if it already exists)
    bool addEdge(const std::string& fromName, const std::string& toName, double weightKm, std::string& error);

    bool hasNode(const std::string& name) const;
    int nodeCount() const { return (int)nodes.size(); }
    const std::vector<GraphNode>& getNodes() const { return nodes; }
    std::vector<GraphEdge> getUniqueEdges() const;

    // 1. Dijkstra's Algorithm: shortest route between 'fromName' and 'toName'
    PathResult dijkstra(const std::string& fromName, const std::string& toName) const;

    // 2. Prim's Algorithm: Minimum Spanning Tree grown from 'startName'
    MSTResult primMST(const std::string& startName = "Home") const;

    // 3. Kruskal's Algorithm: Minimum Spanning Tree using sorted edges + Union-Find
    MSTResult kruskalMST() const;

    // Seeds a realistic connected starter map for a family
    void seedDefaults();
};
