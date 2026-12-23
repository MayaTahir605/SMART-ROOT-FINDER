// Console version of Smart Route Finder (menu driven).
#include <iostream>
#include <string>
#include "RouteFinder.h"
#include "SampleData.h"
#include "RouteHistory.h"

using namespace std;

static int readInt(const string& prompt, long long lo, long long hi, bool* ok = nullptr) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) { if (ok) *ok = false; return 0; }
    try {
        size_t pos; long long v = stoll(line, &pos);
        if (pos == line.size() && v >= lo && v <= hi) { if (ok) *ok = true; return int(v); }
    } catch (...) {}
    if (ok) *ok = false;
    return 0;
}

static int pickCity(const Graph& g, const string& label) {
    for (int i = 0; i < g.locationCount(); ++i) cout << "  " << i + 1 << ". " << g.location(i).name << "\n";
    bool ok;
    int v = readInt(label + " (number): ", 1, g.locationCount(), &ok);
    return ok ? v - 1 : -1;
}

static void printRoute(const RouteFinder& rf, const Route& r, const string& head) {
    cout << head << rf.describe(r) << "\n      " << r.distance << " km | "
              << RouteFinder::formatTime(r.time) << " | PKR " << r.toll << "\n";
}

int main() {
    Graph g; loadPakistanSample(g);
    RouteFinder rf(g);
    RouteHistory history;
    Mode mode = Mode::Distance;

    for (;;) {
        cout << "\n===== Smart Route Finder (Pakistan) =====\n"
                     "Mode: " << modeName(mode) << "   Blocked roads: " << g.blockedCount() << "\n"
                     "1. Find route (+ alternate paths)\n2. Change mode (shortest / critical / toll)\n"
                     "3. Block or unblock a road\n4. Reopen all roads\n"
                     "5. Show network\n6. Recent searches (stack)\n0. Exit\n";
        bool ok;
        int c = readInt("Choice: ", 0, 6, &ok);
        if (!cin) break;
        if (!ok) { cout << "Invalid choice.\n"; continue; }
        if (c == 0) break;

        if (c == 1) {
            cout << "From:\n"; int a = pickCity(g, "From");
            cout << "To:\n";   int b = pickCity(g, "To");
            if (a < 0 || b < 0) { cout << "Invalid city.\n"; continue; }
            RouteReport rep = rf.plan(a, b, mode, 3);
            if (rep.sameCity) { cout << "Please choose two different cities.\n"; continue; }
            if (!rep.reachable) { cout << "No route available - roads are blocked.\n"; continue; }
            for (int id : rep.blockedOnBaseline)
                cout << "[X] Blockage on " << g.roadName(id) << " - using alternate path.\n";
            for (size_t i = 0; i < rep.routes.size(); ++i)
                printRoute(rf, rep.routes[i], i == 0 ? (rep.rerouted ? "Alternate: " : "Best:      ")
                                                     : "Next " + to_string(i) + ":     ");
            history.push(g.location(a).name + " to " + g.location(b).name + " [" + modeName(mode) + "]: " +
                         to_string(rep.routes[0].distance) + " km");
        } else if (c == 2) {
            int m = readInt("1=Shortest path  2=Critical path (time)  3=Toll: ", 1, 3, &ok);
            if (ok) mode = static_cast<Mode>(m - 1); else cout << "Invalid choice.\n";
        } else if (c == 3) {
            for (int i = 0; i < g.roadCount(); ++i)
                if (!g.road(i).removed)
                    cout << "  " << i + 1 << ". " << g.roadName(i) << (g.road(i).blocked ? "  [BLOCKED]" : "") << "\n";
            int id = readInt("Road number: ", 1, g.roadCount(), &ok);
            if (ok && !g.road(id - 1).removed)
                cout << g.roadName(id - 1) << (g.toggleRoad(id - 1) ? " blocked.\n" : " reopened.\n");
            else cout << "Invalid road.\n";
        } else if (c == 4) {
            g.reopenAll(); cout << "All roads reopened.\n";
        } else if (c == 5) {
            cout << g.displayGraph();
        } else if (c == 6) {
            cout << (history.empty() ? "No searches yet.\n" : history.display());
        }
    }
    return 0;
}
