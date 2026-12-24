#include "Graph.h"
#include "textManip.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>

// ---------- Union-Find (Disjoint Set Union) helper for Kruskal's MST ----------
// Think of it as tracking "which group/island is each shop currently connected to?"
// If two shops are already in the same group, adding a road between them makes a LOOP (cycle)!
struct UnionFind {
    std::vector<int> parent;
    std::vector<int> rank;

    explicit UnionFind(int n) : parent(n), rank(n, 0) {
        for (int i = 0; i < n; i++) parent[i] = i; // initially, every shop is its own island
    }

    int find(int x) {
        if (parent[x] != x) parent[x] = find(parent[x]); // path compression (super fast lookup!)
        return parent[x];
    }

    bool unite(int a, int b) {
        int ra = find(a);
        int rb = find(b);
        if (ra == rb) return false; // already connected -> would create a cycle!
        if (rank[ra] < rank[rb]) std::swap(ra, rb);
        parent[rb] = ra;
        if (rank[ra] == rank[rb]) rank[ra]++;
        return true;
    }
};

std::string LocationGraph::normalize(const std::string& name) {
    return tolowerNtrim(name);
}

int LocationGraph::findIndex(const std::string& name) const {
    std::string target = normalize(name);
    for (size_t i = 0; i < nodes.size(); i++) {
        if (normalize(nodes[i].name) == target) return (int)i;
    }
    return -1;
}

bool LocationGraph::hasNode(const std::string& name) const {
    return findIndex(name) != -1;
}

int LocationGraph::addOrGetNode(const std::string& name, double x, double y) {
    std::string clean = trim(name);
    if (clean.empty()) return -1;

    int idx = findIndex(clean);
    if (idx != -1) return idx;

    // Auto-place new custom nodes neatly in a circle if no coordinates were passed
    if (x < 0.0 || y < 0.0) {
        double angle = nodes.size() * 1.15;
        x = 0.5 + 0.34 * std::cos(angle);
        y = 0.5 + 0.34 * std::sin(angle);
    }

    GraphNode node;
    node.id = (int)nodes.size();
    node.name = clean;
    node.x = x;
    node.y = y;

    nodes.push_back(node);
    adj.push_back({}); // give this new node its own empty list of roads
    return node.id;
}

bool LocationGraph::addEdge(const std::string& fromName, const std::string& toName, double weightKm, std::string& error) {
    std::string aClean = trim(fromName);
    std::string bClean = trim(toName);

    if (aClean.empty() || bClean.empty()) { error = "both location names are required"; return false; }
    if (normalize(aClean) == normalize(bClean)) { error = "a location cannot connect to itself"; return false; }
    if (weightKm <= 0.0 || weightKm > 1000.0) { error = "distance must be between 0.1 and 1000 km"; return false; }

    int u = addOrGetNode(aClean);
    int v = addOrGetNode(bClean);

    // If this road already exists, update its distance instead of duplicating
    for (GraphEdge& e : adj[u]) {
        if (e.to == v) {
            e.weight = weightKm;
            for (GraphEdge& rev : adj[v]) {
                if (rev.to == u) { rev.weight = weightKm; break; }
            }
            return true;
        }
    }

    adj[u].push_back({ u, v, weightKm });
    adj[v].push_back({ v, u, weightKm }); // undirected graph: roads go both ways
    return true;
}

std::vector<GraphEdge> LocationGraph::getUniqueEdges() const {
    std::vector<GraphEdge> out;
    for (size_t u = 0; u < adj.size(); u++) {
        for (const GraphEdge& e : adj[u]) {
            if (e.from < e.to) out.push_back(e); // avoid returning (A,B) and (B,A) twice
        }
    }
    return out;
}

// ---------- 1. DIJKSTRA'S SHORTEST PATH ----------
PathResult LocationGraph::dijkstra(const std::string& fromName, const std::string& toName) const {
    PathResult result;
    int start = findIndex(fromName);
    int goal = findIndex(toName);
    if (start == -1 || goal == -1) return result;

    const double INF = std::numeric_limits<double>::infinity();
    int n = (int)nodes.size();
    std::vector<double> dist(n, INF);
    std::vector<int> prev(n, -1);
    std::vector<bool> visited(n, false);

    // Min-heap priority queue: pair<distance_so_far, node_index>
    using PQItem = std::pair<double, int>;
    std::priority_queue<PQItem, std::vector<PQItem>, std::greater<PQItem>> pq;

    dist[start] = 0.0;
    pq.push({ 0.0, start });

    while (!pq.empty()) {
        auto [d, u] = pq.top();
        pq.pop();

        if (visited[u]) continue;
        visited[u] = true;
        result.stepsExplored++;

        if (u == goal) break; // reached target with guaranteed shortest distance!

        for (const GraphEdge& e : adj[u]) {
            double nextDist = d + e.weight;
            if (nextDist < dist[e.to]) {
                dist[e.to] = nextDist;
                prev[e.to] = u;
                pq.push({ nextDist, e.to });
            }
        }
    }

    if (dist[goal] == INF) return result;

    // Reconstruct path backwards from goal -> start, then reverse
    std::vector<std::string> revPath;
    for (int cur = goal; cur != -1; cur = prev[cur]) {
        revPath.push_back(nodes[cur].name);
    }
    std::reverse(revPath.begin(), revPath.end());

    result.found = true;
    result.totalDistance = dist[goal];
    result.path = revPath;
    return result;
}

// ---------- 2. PRIM'S MINIMUM SPANNING TREE ----------
MSTResult LocationGraph::primMST(const std::string& startName) const {
    MSTResult result;
    int n = (int)nodes.size();
    if (n == 0) return result;

    int start = findIndex(startName);
    if (start == -1) start = 0;

    std::vector<bool> inTree(n, false);
    inTree[start] = true;
    int connectedCount = 1;

    // Min-heap storing candidate edges: (weight, from, to)
    using EdgeKey = std::tuple<double, int, int>;
    std::priority_queue<EdgeKey, std::vector<EdgeKey>, std::greater<EdgeKey>> pq;

    for (const GraphEdge& e : adj[start]) {
        pq.push({ e.weight, e.from, e.to });
    }

    while (!pq.empty() && connectedCount < n) {
        auto [w, u, v] = pq.top();
        pq.pop();

        if (inTree[v]) continue; // destination already inside our tree

        inTree[v] = true;
        connectedCount++;
        result.edges.push_back({ u, v, w });
        result.totalDistance += w;
        result.order.push_back(nodes[u].name + " -> " + nodes[v].name);

        for (const GraphEdge& e : adj[v]) {
            if (!inTree[e.to]) pq.push({ e.weight, e.from, e.to });
        }
    }

    result.connected = (connectedCount == n);
    return result;
}

// ---------- 3. KRUSKAL'S MINIMUM SPANNING TREE ----------
MSTResult LocationGraph::kruskalMST() const {
    MSTResult result;
    int n = (int)nodes.size();
    if (n == 0) return result;

    std::vector<GraphEdge> allEdges = getUniqueEdges();
    // Sort all roads from shortest km to longest km
    std::sort(allEdges.begin(), allEdges.end(), [](const GraphEdge& a, const GraphEdge& b) {
        return a.weight < b.weight;
    });

    UnionFind uf(n);
    for (const GraphEdge& e : allEdges) {
        if (uf.unite(e.from, e.to)) { // only add if it doesn't form a cycle
            result.edges.push_back(e);
            result.totalDistance += e.weight;
            result.order.push_back(nodes[e.from].name + " -> " + nodes[e.to].name);
            if ((int)result.edges.size() == n - 1) break;
        }
    }

    result.connected = ((int)result.edges.size() == n - 1);
    return result;
}

// ---------- STARTER FAMILY MAP ----------
void LocationGraph::seedDefaults() {
    addOrGetNode("Home", 0.12, 0.50);
    addOrGetNode("Market", 0.34, 0.22);
    addOrGetNode("Pharmacy", 0.34, 0.78);
    addOrGetNode("Bakery", 0.56, 0.50);
    addOrGetNode("Mall", 0.76, 0.20);
    addOrGetNode("Clinic", 0.78, 0.80);
    addOrGetNode("School", 0.90, 0.45);
    addOrGetNode("Fuel", 0.52, 0.14);

    std::string ignored;
    addEdge("Home", "Market", 2.4, ignored);
    addEdge("Home", "Pharmacy", 3.1, ignored);
    addEdge("Home", "Bakery", 4.9, ignored);
    addEdge("Market", "Fuel", 1.8, ignored);
    addEdge("Market", "Bakery", 2.0, ignored);
    addEdge("Market", "Mall", 3.8, ignored);
    addEdge("Fuel", "Mall", 2.2, ignored);
    addEdge("Pharmacy", "Bakery", 2.3, ignored);
    addEdge("Pharmacy", "Clinic", 4.2, ignored);
    addEdge("Bakery", "Mall", 2.1, ignored);
    addEdge("Bakery", "Clinic", 2.6, ignored);
    addEdge("Mall", "School", 2.9, ignored);
    addEdge("Clinic", "School", 3.4, ignored);
}
