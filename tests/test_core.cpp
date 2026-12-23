#include <cassert>
#include <iostream>
#include "../core/RouteFinder.h"
#include "../core/SampleData.h"
#include "../core/RouteHistory.h"

using namespace std;

static int passed = 0;
#define CHECK(c) do { if (!(c)) { cerr << "FAIL line " << __LINE__ << ": " #c "\n"; return 1; } ++passed; } while (0)

int main() {
    Graph g; loadPakistanSample(g);
    RouteFinder rf(g);
    int ckw = g.findLocation("chakwal"), lhr = g.findLocation("Lahore");
    int isb = g.findLocation("Islamabad"), mwl = g.findLocation("Mianwali");
    int guj = g.findLocation("Gujrat"), jhl = g.findLocation("Jhelum");
    CHECK(ckw >= 0 && lhr >= 0 && g.findLocation("Nowhere") == -1);

    // Demo result: Chakwal -> Jhelum -> Gujrat -> Lahore, 240 km, 3h45, PKR 300
    Route r = rf.dijkstra(ckw, lhr, Mode::Distance);
    CHECK(r.found && r.distance == 240 && r.time == 225 && r.toll == 300);
    CHECK(rf.describe(r) == "Chakwal -> Jhelum -> Gujrat -> Lahore");
    CHECK(RouteFinder::formatTime(r.time) == "3 h 45 min");

    // Other modes work and give valid routes
    Route rt = rf.dijkstra(ckw, lhr, Mode::Time);
    CHECK(rt.found && rt.time <= r.time);
    Route rc = rf.dijkstra(ckw, lhr, Mode::Toll);
    CHECK(rc.found && rc.toll <= r.toll);
    CHECK(rc.toll == 250 && rc.distance == 290);  // Chakwal-Jhelum-Lahore is cheapest
    CHECK(rf.describe(rt) != "" );

    // Blockage -> alternate path
    int road = g.findRoad(guj, lhr);
    g.setBlocked(road, true);
    RouteReport rep = rf.plan(ckw, lhr, Mode::Distance, 3);
    CHECK(rep.reachable && rep.rerouted && rep.blockedOnBaseline.size() == 1);
    CHECK(rep.routes[0].distance == 290);  // Chakwal-Jhelum-Lahore = 60+230
    CHECK(rf.describe(rep.routes[0]) == "Chakwal -> Jhelum -> Lahore");
    g.reopenAll();

    // k alternates are ordered, distinct, loop-free
    RouteReport rep2 = rf.plan(ckw, lhr, Mode::Distance, 3);
    CHECK(rep2.routes.size() == 4 && !rep2.rerouted);
    for (size_t i = 1; i < rep2.routes.size(); ++i) {
        CHECK(!RouteFinder::better(rep2.routes[i], rep2.routes[i - 1], Mode::Distance));
        CHECK(rep2.routes[i].roads != rep2.routes[i - 1].roads);
    }
    CHECK(rep2.routes[1].distance == 290);   // next shortest

    // Unreachable: isolate Mianwali
    g.setBlocked(g.findRoad(ckw, mwl), true);
    g.setBlocked(g.findRoad(g.findLocation("Talagang"), mwl), true);
    g.setBlocked(g.findRoad(g.findLocation("Sargodha"), mwl), true);
    CHECK(!rf.bfs(ckw, mwl));
    RouteReport rep3 = rf.plan(ckw, mwl, Mode::Distance);
    CHECK(!rep3.reachable && rep3.routes.empty());
    CHECK(rf.dfs(mwl).size() == 1);
    g.reopenAll();
    CHECK(int(rf.dfs(mwl).size()) == g.locationCount() && g.locationCount() == 16);

    // Additional cities are connected and routable
    int pew = g.findLocation("Peshawar"), mtn = g.findLocation("Multan"), skt = g.findLocation("Sialkot");
    CHECK(pew >= 0 && mtn >= 0 && skt >= 0);
    CHECK(rf.bfs(pew, mtn) && rf.bfs(skt, mwl));
    Route rp = rf.dijkstra(pew, lhr, Mode::Distance);
    CHECK(rp.found && rp.distance > 0);
    Route rm = rf.dijkstra(mtn, lhr, Mode::Distance);
    CHECK(rm.found && rm.distance == 350);   // Multan - Sahiwal - Lahore

    // Same city
    CHECK(rf.plan(isb, isb, Mode::Time).sameCity);

    // Validation
    string err;
    CHECK(g.addRoad(ckw, ckw, 5, 5, 0, &err) == -1 && !err.empty());
    CHECK(g.addRoad(ckw, lhr, 0, 5, 0, &err) == -1);
    CHECK(g.addRoad(ckw, lhr, 5, -1, 0, &err) == -1);
    CHECK(g.addRoad(ckw, lhr, 5, 5, -1, &err) == -1);
    CHECK(g.addRoad(ckw, jhl, 5, 5, 0, &err) == -1);   // duplicate
    CHECK(g.addRoad(lhr, ckw, 200, 150, 0, &err) != -1);  // toll 0 allowed
    Route r2 = rf.dijkstra(ckw, lhr, Mode::Distance);
    CHECK(r2.distance == 200);                         // new road is used
    CHECK(g.removeRoad(g.findRoad(ckw, lhr)) && g.findRoad(ckw, lhr) == -1);

    // Stack
    RouteHistory h; h.push("a"); h.push("b");
    CHECK(h.pop() == "b" && h.size() == 1);

    // Heap sanity
    PriorityQueue pq;
    for (int i = 50; i > 0; --i) pq.insert(i, 0, i);
    long long last = 0;
    while (!pq.empty()) { long long p = pq.extractMin().primary; CHECK(p >= last); last = p; }

    cout << "All " << passed << " checks passed.\n";
    return 0;
}
