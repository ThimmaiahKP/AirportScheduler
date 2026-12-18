cmake_minimum_required(VERSION 3.20)

project(AirportScheduler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Widgets
)

add_executable(AirportScheduler

    src/main.cpp

    # Core
    src/core/Scheduler.cpp
    src/core/SimulationController.cpp

    # GUI - Member 2
    src/gui/MainWindow.cpp
    src/gui/AirportView.cpp
    src/gui/AddAircraftDialog.cpp
    src/gui/SimulationSetupDialog.cpp

    # Animation - Member 3
    src/animation/AircraftItem.cpp
    src/animation/AnimationController.cpp

    # Graph / Pathfinding - Member 4
    src/graph/AirportGraph.cpp
    src/graph/PathFinder.cpp

    # Events - Member 5
    src/events/EventManager.cpp

    # Visualizer / Statistics - Member 6
    src/visualizer/DataStructureVisualizer.cpp
    src/visualizer/StatisticsPanel.cpp
)

target_include_directories(AirportScheduler PRIVATE
    src
    src/core
    src/gui
    src/animation
    src/graph
    src/events
    src/visualizer
)

target_link_libraries(AirportScheduler PRIVATE
    Qt6::Core
    Qt6::Widgets
)