// Route finding on top of Graph:
//   - Dijkstra (manual min-heap) for Shortest path (Distance), Critical path
//     (Time) and Toll modes, with distance as deterministic tie-breaker
//   - BFS / DFS reachability checks
//   - Route reconstruction through predecessor arrays
//   - Blockage handling (closed roads are ignored)
//   - Alternate paths: Yen's algorithm gives the next-shortest / next-critical routes
#pragma once
#include <string>
#include <vector>
#include "Graph.h"
#include "PriorityQueue.h"

using namespace std;

enum class Mode { Distance, Time, Toll };

inline const char* modeName(Mode m) {
    switch (m) {
        case Mode::Distance: return "Shortest path (distance)";
        case Mode::Time:     return "Critical path (time)";
        default:             return "Lowest toll";
    }
}

struct Route {
    bool found = false;
    vector<int> nodes;      // cities in travel order
    vector<int> roads;      // road ids, nodes.size()-1 entries
    long long distance = 0;      // km
    long long time = 0;          // minutes
    long long toll = 0;          // PKR
};

// Everything the GUI needs for one source/destination query.
struct RouteReport {
    bool sameCity = false;
    bool reachable = false;          // BFS over open roads
    Route baseline;                  // best route if NO road were blocked
    vector<int> blockedOnBaseline;  // closed roads that sit on the baseline (the "X")
    vector<Route> routes;       // routes[0] = best open route, [1..] = alternates
    bool rerouted = false;           // blockage forced a different route than baseline
};

class RouteFinder {
public:
    explicit RouteFinder(const Graph& g) : g_(g) {}

    // Dijkstra over open roads.
    Route dijkstra(int src, int dst, Mode mode) const;
    // Dijkstra with extra bans (used by Yen's algorithm); respectBlocked=false
    // ignores closures entirely (used for the "what if nothing were blocked" baseline).
    Route dijkstraRestricted(int src, int dst, Mode mode,
                             const vector<char>& bannedRoads,
                             const vector<char>& bannedNodes,
                             bool respectBlocked = true) const;

    // BFS: can dst be reached from src over open roads?
    bool bfs(int src, int dst) const;
    // DFS: every city reachable from src over open roads (visit order).
    vector<int> dfs(int src) const;

    // Up to k best loop-free routes, best first (Yen's algorithm).
    vector<Route> kBestRoutes(int src, int dst, Mode mode, int k) const;

    // Full query: baseline, blockage detection, best + alternates.
    RouteReport plan(int src, int dst, Mode mode, int alternates = 3) const;

    // Builds a Route (with totals) from an ordered list of roads.
    Route buildRoute(const vector<int>& nodes, const vector<int>& roads) const;
    // Walks predecessor arrays back from dst and reverses to travel order.
    Route reconstructPath(int src, int dst, const vector<int>& prevNode,
                          const vector<int>& prevRoad) const;

    string describe(const Route& r) const;       // "A -> B -> C"
    static string formatTime(long long minutes); // "3 h 45 min"

    // Selected-mode cost followed by distance (tie-breaker).
    static bool better(const Route& a, const Route& b, Mode m);
    static long long primaryCost(const Route& r, Mode m);

private:
    const Graph& g_;
    static long long weight(const Road& r, Mode m);
    static bool samePath(const Route& a, const Route& b) { return a.roads == b.roads; }
};
