#include "Graph.h"
#include <sstream>

using namespace std;

int Graph::addLocation(const string& name, double x, double y) {
    if (name.empty() || index_.search(name) != -1) return -1;
    int id = int(locations_.size());
    locations_.push_back({id, name, x, y});
    adj_.push_back(nullptr);
    index_.insert(name, id);
    return id;
}

string Graph::validateRoad(int a, int b, long long dist, long long time, long long toll) const {
    int n = locationCount();
    if (a < 0 || a >= n || b < 0 || b >= n) return "Please choose two valid cities.";
    if (a == b) return "A road cannot connect a city to itself.";
    if (dist <= 0) return "Distance must be greater than zero.";
    if (time <= 0) return "Estimated time must be greater than zero.";
    if (toll < 0) return "Toll must be zero or greater.";
    if (findRoad(a, b) != -1) return "A road between these two cities already exists.";
    return "";
}

int Graph::addRoad(int a, int b, int dist, int time, int toll, string* error) {
    string e = validateRoad(a, b, dist, time, toll);
    if (!e.empty()) { if (error) *error = e; return -1; }
    int id = int(roads_.size());
    roads_.push_back({a, b, dist, time, toll, false, false});
    pushEdge(a, b, id);
    pushEdge(b, a, id);
    return id;
}

bool Graph::removeRoad(int roadId) {
    if (roadId < 0 || roadId >= int(roads_.size()) || roads_[roadId].removed) return false;
    roads_[roadId].removed = true;
    eraseEdge(roads_[roadId].a, roadId);
    eraseEdge(roads_[roadId].b, roadId);
    return true;
}

int Graph::findRoad(int a, int b) const {
    for (const Edge* e = (a >= 0 && a < int(adj_.size())) ? adj_[a] : nullptr; e; e = e->next)
        if (e->destination == b) return e->roadId;
    return -1;
}

bool Graph::toggleRoad(int roadId) {
    roads_[roadId].blocked = !roads_[roadId].blocked;
    return roads_[roadId].blocked;
}

void Graph::reopenAll() { for (Road& r : roads_) r.blocked = false; }

int Graph::blockedCount() const {
    int c = 0;
    for (const Road& r : roads_) if (!r.removed && r.blocked) ++c;
    return c;
}

string Graph::roadName(int roadId) const {
    return locations_[roads_[roadId].a].name + " - " + locations_[roads_[roadId].b].name;
}

string Graph::displayGraph() const {
    ostringstream os;
    for (const Location& l : locations_) {
        os << l.name << ":";
        for (const Edge* e = adj_[l.id]; e; e = e->next) {
            const Road& r = roads_[e->roadId];
            os << "  -> " << locations_[e->destination].name << " (" << r.distance << " km, "
               << r.time << " min, PKR " << r.toll << (r.blocked ? ", BLOCKED" : "") << ")";
        }
        os << "\n";
    }
    return os.str();
}

void Graph::pushEdge(int from, int to, int roadId) {
    adj_[from] = new Edge{to, roadId, adj_[from]};
}

void Graph::eraseEdge(int from, int roadId) {
    Edge* prev = nullptr;
    for (Edge* e = adj_[from]; e; prev = e, e = e->next) {
        if (e->roadId == roadId) {
            if (prev) prev->next = e->next; else adj_[from] = e->next;
            delete e;
            return;
        }
    }
}

void Graph::clearAdjacency() {
    for (Edge*& h : adj_) {
        while (h) { Edge* t = h; h = t->next; delete t; }
    }
}
