# Smart Route Finder - Pakistan Route Finder
Data Structures and Algorithms project (Bahria University Islamabad, BS(SE)-3A, Fall 2026)
Maya Tahir (09-131252-036) and Amaan Akbar (09-131252-043). Submitted to Engr. Ammir.

C++17 weighted-graph route planner with a Qt GUI and a console version.

## Features from the proposal
- 16 Pakistani cities, 28 roads (distance km, time min, toll PKR)
- Dijkstra with a hand-written min-heap, distance as deterministic tie-breaker
- Optimize by distance / time / toll, route reconstruction via predecessor arrays
- Click a road to close/reopen it, "Reopen all roads"
- No-route message, same-city message, invalid input handling

## Items from the handwritten notes (page 8)
| Note | Implementation |
|---|---|
| Options: Shortest path | Mode::Distance (lowest km) |
| Critical path | Mode::Time (time-critical route, lowest minutes) |
| Blockage | Click a road -> closed (red dashed). Closed roads are ignored |
| X Alternate path | If a closed road lies on the original best route it is marked with a red X and the app reroutes (`RouteReport::blockedOnBaseline`, `rerouted`) |
| Next shortest / critical path | Yen's k-best routes algorithm: best + 3 alternates, ranked by the selected mode (`RouteFinder::kBestRoutes`) |
| GUI | Qt desktop GUI (`gui/`) |

## Data structures (matches the UML diagram)
`Graph` (adjacency lists + road table), `Edge`, `Location`, `PriorityQueue` (binary min-heap),
`HashTable` (city-name lookup, chaining), `RouteHistory` (stack, used by the console version),
`RouteFinder` (dijkstra, bfs, dfs, reconstructPath, kBestRoutes).
BFS is used for the reachability / no-route check, DFS lists reachable cities.

## Build
    cmake -S . -B build
    cmake --build build
    ./build/SmartRouteFinder      # GUI (needs Qt 6 or Qt 5 Widgets)
    ./build/route_cli             # console version
    ctest --test-dir build        # unit checks
Without Qt installed, only the console version and tests are built.
Ubuntu: `sudo apt install cmake qt6-base-dev`.  Windows: Qt Creator -> open CMakeLists.txt.

## Sample data
Distances are from the GUI demo. Times and tolls are sample values chosen so that
Chakwal -> Lahore (shortest path) gives the demo result: Chakwal -> Jhelum -> Gujrat -> Lahore,
240 km, 3 h 45 min, PKR 300. Replace them in `core/SampleData.h` with verified data if needed.

## Layout
    core/   Graph, RouteFinder, PriorityQueue, HashTable, RouteHistory, SampleData (no Qt)
    gui/    MapWidget (drawing + road clicks), MainWindow (controls), main
    cli/    console menu
    tests/  unit tests
