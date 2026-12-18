# Intelligent Runway Scheduling System

An interactive airport operations simulator that applies Data
Structures and Algorithms to dynamic aircraft scheduling,
runway allocation and shortest-path navigation.

## Project Motivation

The objective of this project is to explore the practical
applications of Data Structures and Algorithms beyond
traditional programming exercises.

A deliberate technical constraint was to implement the
application entirely in C++, using the C++ Standard Library
and Qt 6, without relying on other programming languages
or web-based frameworks.

## Features

- Dynamic aircraft priority scheduling
- Emergency aircraft prioritization
- Fuel-based priority calculation
- Multiple runway management
- Aircraft landing and takeoff simulation
- Graph-based airport navigation
- Real-time aircraft animation
- Dynamic weather and operational events
- Interactive data structure visualization
- Airport performance statistics
- Automatic and manual aircraft generation

## Data Structures and Algorithms

| Data Structure / Algorithm | Application |
|---|---|
| Priority Queue | Aircraft priority scheduling |
| Max Heap | Highest-priority aircraft selection |
| Hash Table (unordered_map) | Efficient aircraft lookup and updates |
| Vector | Runway management and completed aircraft records |
| Graph | Airport taxiway and runway connectivity |
| Adjacency List | Efficient graph representation |
| Dijkstra's Algorithm | Shortest-path aircraft navigation |

## Technology Stack

- **Language:** C++17
- **Libraries:** C++ Standard Library (STL)
- **GUI Framework:** Qt 6
- **Build System:** CMake
- **Architecture:** Modular, object-oriented design

## Project Architecture

```text
AirportScheduler/
├── assets/screenshots
├── docs/
├── src/
│   ├── core/
│   ├── gui/
│   ├── animation/
│   ├── graph/
│   ├── events/
│   └── visualizer/
├── tests/
├── CMakeLists.txt
└── README.md
```

## Scheduling Mechanism

Aircraft priorities are dynamically calculated based on:

- Emergency status
- Remaining fuel
- Waiting time
- Flight delays
- Connecting passengers
- Flight operation type

The scheduler selects the highest-priority waiting aircraft
and assigns it to an available runway.

## Screenshots

## Application Screenshots

### 1. Airport Operations Dashboard

Real-time aircraft movement, dynamic runway allocation,
aircraft scheduling and operational monitoring.

![Airport Dashboard](assets/screenshots/Screenshot%202026-12-18%20074917.webp)

### 2. Dynamic Runway Management

Runway maintenance and dynamic allocation of aircraft
to available runways.

![Runway Management](assets/screenshots/Screenshot%202026-12-18%20074944.webp)

### 3. Priority Queue and Max-Heap Visualization

Visualization of aircraft priorities, with emergency
aircraft positioned at the root of the max-heap.

![Priority Queue](assets/screenshots/Screenshot%202026-12-18%20075249.webp)

### 4. Hash Map and Aircraft Lookup

Key-value representation of aircraft records managed
using the C++ STL unordered_map.

![Aircraft Lookup](assets/screenshots/Screenshot%202026-12-18%20075311.webp)

### 5. Simulation Analytics

Live operational statistics, including aircraft throughput,
emergencies handled, average waiting time and runway utilization.

![Simulation Analytics](assets/screenshots/Screenshot%202026-12-18%20075321.webp)

### 6. Graph-Based Navigation

Weighted airport graph with highlighted aircraft routes
calculated using Dijkstra's shortest-path algorithm.

![Airport Graph](assets/screenshots/Screenshot%202026-12-18%20075330.webp)

## Build and Run

### Prerequisites

- C++17 compatible compiler
- Qt 6
- CMake
- MinGW (for the Windows build configuration)

### Build

```bash
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
```

### Run on Windows

```powershell
.\build\AirportScheduler.exe
```

## Learning Outcomes

- Practical implementation of data structures
- Algorithm selection and efficiency
- Dynamic priority management
- Graph-based pathfinding
- Object-oriented programming
- Event-driven programming
- GUI development using C++
- Integration of algorithms with real-time visualization

## Disclaimer

This application is an educational simulation and is not
intended for real-world air traffic control operations.