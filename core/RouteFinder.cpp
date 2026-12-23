#include "RouteFinder.h"
#include <climits>
#include <algorithm>

using namespace std;

long long RouteFinder::weight(const Road& r, Mode m) {
    switch (m) {
        case Mode::Distance: return r.distance;
        case Mode::Time:     return r.time;
        default:             return r.toll;
    }
}

long long RouteFinder::primaryCost(const Route& r, Mode m) {
    switch (m) {
        case Mode::Distance: return r.distance;
        case Mode::Time:     return r.time;
        default:             return r.toll;
    }
}

bool RouteFinder::better(const Route& a, const Route& b, Mode m) {
    long long pa = primaryCost(a, m), pb = primaryCost(b, m);
    if (pa != pb) return pa < pb;
    return a.distance < b.distance;
}

Route RouteFinder::buildRoute(const vector<int>& nodes, const vector<int>& roads) const {
    Route r;
    r.found = !nodes.empty();
    r.nodes = nodes;
    r.roads = roads;
    for (int id : roads) {
        const Road& rd = g_.road(id);
        r.distance += rd.distance;
        r.time += rd.time;
        r.toll += rd.toll;
    }
    return r;
}

Route RouteFinder::reconstructPath(int src, int dst, const vector<int>& prevNode,
                                   const vector<int>& prevRoad) const {
    vector<int> nodes, roads;
    for (int v = dst; v != -1; v = prevNode[v]) {
        nodes.push_back(v);
        if (v == src) break;
        roads.push_back(prevRoad[v]);
    }
    reverse(nodes.begin(), nodes.end());
    reverse(roads.begin(), roads.end());
    return buildRoute(nodes, roads);
}

Route RouteFinder::dijkstraRestricted(int src, int dst, Mode mode,
                                      const vector<char>& bannedRoads,
                                      const vector<char>& bannedNodes,
                                      bool respectBlocked) const {
    const int n = g_.locationCount();
    if (src < 0 || dst < 0 || src >= n || dst >= n) return Route();
    if (src == dst) return buildRoute({src}, {});
    if (!bannedNodes.empty() && (bannedNodes[src] || bannedNodes[dst])) return Route();

    const long long INF = LLONG_MAX / 4;
    vector<long long> cost(n, INF), tie(n, INF);   // tie = distance
    vector<int> prevNode(n, -1), prevRoad(n, -1);
    vector<char> done(n, 0);

    PriorityQueue pq;
    cost[src] = 0; tie[src] = 0;
    pq.insert(0, 0, src);

    while (!pq.empty()) {
        HeapNode top = pq.extractMin();
        int u = top.vertex;
        if (done[u]) continue;           // stale heap entry
        done[u] = 1;
        if (u == dst) break;
        for (const Edge* e = g_.edges(u); e; e = e->next) {
            const Road& rd = g_.road(e->roadId);
            int v = e->destination;
            if (respectBlocked && rd.blocked) continue;
            if (!bannedRoads.empty() && bannedRoads[e->roadId]) continue;
            if (!bannedNodes.empty() && bannedNodes[v]) continue;
            if (done[v]) continue;
            long long nc = cost[u] + weight(rd, mode);
            long long nt = tie[u] + rd.distance;
            if (nc < cost[v] || (nc == cost[v] && nt < tie[v])) {
                cost[v] = nc; tie[v] = nt;
                prevNode[v] = u; prevRoad[v] = e->roadId;
                pq.insert(nc, nt, v);
            }
        }
    }
    if (!done[dst]) return Route();
    return reconstructPath(src, dst, prevNode, prevRoad);
}

Route RouteFinder::dijkstra(int src, int dst, Mode mode) const {
    return dijkstraRestricted(src, dst, mode, {}, {}, true);
}

bool RouteFinder::bfs(int src, int dst) const {
    const int n = g_.locationCount();
    if (src < 0 || dst < 0 || src >= n || dst >= n) return false;
    vector<char> seen(n, 0);
    vector<int> q;                 // array-based queue
    q.push_back(src); seen[src] = 1;
    for (size_t head = 0; head < q.size(); ++head) {
        int u = q[head];
        if (u == dst) return true;
        for (const Edge* e = g_.edges(u); e; e = e->next) {
            if (g_.road(e->roadId).blocked || seen[e->destination]) continue;
            seen[e->destination] = 1;
            q.push_back(e->destination);
        }
    }
    return false;
}

vector<int> RouteFinder::dfs(int src) const {
    const int n = g_.locationCount();
    vector<int> order;
    if (src < 0 || src >= n) return order;
    vector<char> seen(n, 0);
    vector<int> stack;             // explicit stack
    stack.push_back(src);
    while (!stack.empty()) {
        int u = stack.back(); stack.pop_back();
        if (seen[u]) continue;
        seen[u] = 1;
        order.push_back(u);
        for (const Edge* e = g_.edges(u); e; e = e->next)
            if (!g_.road(e->roadId).blocked && !seen[e->destination])
                stack.push_back(e->destination);
    }
    return order;
}

vector<Route> RouteFinder::kBestRoutes(int src, int dst, Mode mode, int k) const {
    vector<Route> A;
    if (k <= 0 || src == dst) return A;
    Route first = dijkstra(src, dst, mode);
    if (!first.found) return A;
    A.push_back(first);

    vector<Route> B;               // candidate pool
    const int n = g_.locationCount(), m = g_.roadCount();

    while (int(A.size()) < k) {
        const Route& prev = A.back();
        for (size_t i = 0; i + 1 < prev.nodes.size(); ++i) {
            int spur = prev.nodes[i];
            vector<char> bannedRoads(m, 0), bannedNodes(n, 0);
            // Ban the next road of every accepted route sharing this root.
            for (const Route& p : A) {
                if (p.roads.size() > i &&
                    equal(prev.nodes.begin(), prev.nodes.begin() + i + 1, p.nodes.begin()))
                    bannedRoads[p.roads[i]] = 1;
            }
            // Root-path cities (except the spur city) cannot be revisited.
            for (size_t j = 0; j < i; ++j) bannedNodes[prev.nodes[j]] = 1;

            Route spurPath = dijkstraRestricted(spur, dst, mode, bannedRoads, bannedNodes, true);
            if (!spurPath.found) continue;

            vector<int> nodes(prev.nodes.begin(), prev.nodes.begin() + i);
            vector<int> roads(prev.roads.begin(), prev.roads.begin() + i);
            nodes.insert(nodes.end(), spurPath.nodes.begin(), spurPath.nodes.end());
            roads.insert(roads.end(), spurPath.roads.begin(), spurPath.roads.end());
            Route cand = buildRoute(nodes, roads);

            bool dup = false;
            for (const Route& x : B) if (samePath(x, cand)) { dup = true; break; }
            for (const Route& x : A) if (samePath(x, cand)) { dup = true; break; }
            if (!dup) B.push_back(cand);
        }
        if (B.empty()) break;
        size_t best = 0;
        for (size_t j = 1; j < B.size(); ++j)
            if (better(B[j], B[best], mode)) best = j;
        A.push_back(B[best]);
        B.erase(B.begin() + best);
    }
    return A;
}

RouteReport RouteFinder::plan(int src, int dst, Mode mode, int alternates) const {
    RouteReport rep;
    if (src == dst) { rep.sameCity = true; return rep; }

    // Route if every road were open -> detects which closed roads hurt ("X").
    rep.baseline = dijkstraRestricted(src, dst, mode, {}, {}, /*respectBlocked=*/false);
    if (rep.baseline.found)
        for (int id : rep.baseline.roads)
            if (g_.road(id).blocked) rep.blockedOnBaseline.push_back(id);

    rep.reachable = bfs(src, dst);
    if (!rep.reachable) return rep;

    rep.routes = kBestRoutes(src, dst, mode, 1 + alternates);
    rep.rerouted = !rep.blockedOnBaseline.empty();
    return rep;
}

string RouteFinder::describe(const Route& r) const {
    string s;
    for (size_t i = 0; i < r.nodes.size(); ++i) {
        if (i) s += " -> ";
        s += g_.location(r.nodes[i]).name;
    }
    return s;
}

string RouteFinder::formatTime(long long minutes) {
    long long h = minutes / 60, m = minutes % 60;
    if (h == 0) return to_string(m) + " min";
    return to_string(h) + " h " + to_string(m) + " min";
}
