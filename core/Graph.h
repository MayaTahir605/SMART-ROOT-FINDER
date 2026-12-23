// Weighted, undirected graph: cities = vertices, roads = edges.
// Each road is stored once in a road table and referenced from the adjacency
// list of BOTH its end cities (i.e. two directed edges per road).
#pragma once
#include <string>
#include <vector>
#include "HashTable.h"

using namespace std;

struct Location {
    int id;
    string name;
    double x, y;          // schematic map position (0..1) used by the GUI
};

struct Road {
    int a, b;             // end cities
    int distance;         // km
    int time;             // minutes
    int toll;             // PKR
    bool blocked;         // true = closed (blockage)
    bool removed;         // true = deleted from network
};

// Adjacency-list node (linked list per city).
struct Edge {
    int destination;
    int roadId;
    Edge* next;
};

class Graph {
public:
    Graph() {}
    ~Graph() { clearAdjacency(); }
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    // ---- cities ----
    int addLocation(const string& name, double x = 0.5, double y = 0.5);
    int findLocation(const string& name) const { return index_.search(name); }
    int locationCount() const { return int(locations_.size()); }
    const Location& location(int id) const { return locations_[id]; }

    // ---- roads ----
    // Returns "" when the road is valid, otherwise a human-readable reason.
    string validateRoad(int a, int b, long long dist, long long time, long long toll) const;
    // Returns the new road id, or -1 (and fills *error) when invalid.
    int addRoad(int a, int b, int dist, int time, int toll, string* error = nullptr);
    bool removeRoad(int roadId);
    int findRoad(int a, int b) const;                 // -1 if none
    int roadCount() const { return int(roads_.size()); }   // includes removed slots
    const Road& road(int id) const { return roads_[id]; }
    int otherEnd(int roadId, int city) const {
        return roads_[roadId].a == city ? roads_[roadId].b : roads_[roadId].a;
    }

    // ---- blockages ----
    bool toggleRoad(int roadId);       // returns new blocked state
    void setBlocked(int roadId, bool blocked) { roads_[roadId].blocked = blocked; }
    void reopenAll();
    int blockedCount() const;

    // ---- traversal ----
    const Edge* edges(int city) const { return adj_[city]; }

    string displayGraph() const;
    string roadName(int roadId) const;           // "A - B"

private:
    vector<Location> locations_;
    vector<Road> roads_;
    vector<Edge*> adj_;
    HashTable index_;

    void clearAdjacency();
    void pushEdge(int from, int to, int roadId);
    void eraseEdge(int from, int roadId);
};
