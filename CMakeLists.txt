cmake_minimum_required(VERSION 3.16)
project(SmartRouteFinder LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- DSA core (no Qt dependency) ----
add_library(routecore STATIC core/Graph.cpp core/RouteFinder.cpp)
target_include_directories(routecore PUBLIC core)

# ---- Console version + unit tests (always built) ----
add_executable(route_cli cli/main.cpp)
target_link_libraries(route_cli routecore)

add_executable(test_core tests/test_core.cpp)
target_link_libraries(test_core routecore)
enable_testing()
add_test(NAME core COMMAND test_core)

# ---- Qt GUI (built when Qt 6 or Qt 5 is found) ----
find_package(Qt6 QUIET COMPONENTS Widgets)
if(NOT Qt6_FOUND)
    find_package(Qt5 QUIET COMPONENTS Widgets)
endif()

if(Qt6_FOUND OR Qt5_FOUND)
    set(CMAKE_AUTOMOC ON)
    add_executable(SmartRouteFinder gui/main.cpp gui/MainWindow.cpp gui/MapWidget.cpp)
    if(Qt6_FOUND)
        target_link_libraries(SmartRouteFinder routecore Qt6::Widgets)
    else()
        target_link_libraries(SmartRouteFinder routecore Qt5::Widgets)
    endif()
else()
    message(WARNING "Qt not found - only the console version and tests will be built.")
endif()
