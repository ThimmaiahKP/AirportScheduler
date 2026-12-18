#include <QApplication>
#include <QPointF>
#include <QVector>
#include <QStringList>
#include <QList>
#include <QTimer>
#include <QRandomGenerator>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "gui/MainWindow.h"

#include "core/SimulationController.h"

#include "animation/AnimationController.h"

#include "graph/AirportGraph.h"
#include "graph/PathFinder.h"

#include "events/EventManager.h"
#include "events/Event.h"

#include "visualizer/DataStructureVisualizer.h"
#include "visualizer/StatisticsPanel.h"


// ============================================================
// GENERAL HELPERS
// ============================================================

static double distanceBetween(
    double x1,
    double y1,
    double x2,
    double y2
)
{
    const double dx = x2 - x1;
    const double dy = y2 - y1;

    return std::sqrt(
        dx * dx + dy * dy
    );
}


static std::string nodeTypeToString(
    NodeType type
)
{
    switch (type)
    {
        case NodeType::Gate:
            return "Gate";

        case NodeType::Taxiway:
            return "Taxiway";

        case NodeType::RunwayEntrance:
            return "Runway Entrance";

        case NodeType::RunwayExit:
            return "Runway Exit";

        case NodeType::Runway:
            return "Runway";
    }

    return "Location";
}


static std::string aircraftStatusToString(
    AircraftStatus status
)
{
    switch (status)
    {
        case AircraftStatus::Waiting:
            return "Waiting";

        case AircraftStatus::Taxiing:
            return "Taxiing";

        case AircraftStatus::Landing:
            return "Landing";

        case AircraftStatus::TakingOff:
            return "Taking Off";

        case AircraftStatus::Completed:
            return "Completed";

        case AircraftStatus::Emergency:
            return "Emergency";

        case AircraftStatus::Cancelled:
            return "Cancelled";
    }

    return "Unknown";
}


// ============================================================
// MAIN
// ============================================================

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);


    // ========================================================
    // MAIN APPLICATION OBJECTS
    // ========================================================

    MainWindow window;

    SimulationController controller;

    AnimationController animationController(
        window.getAirportView()->scene(),
        &window
    );

    AirportGraph airportGraph;

    EventManager eventManager(&window);


    // ========================================================
    // MEMBER 6 WIDGETS
    // ========================================================

    auto* dataStructureVisualizer =
        new DataStructureVisualizer();

    auto* statisticsPanel =
        new StatisticsPanel();


    window.setDataStructuresWidget(
        dataStructureVisualizer
    );

    window.setStatisticsWidget(
        statisticsPanel
    );


    // ========================================================
    // SIMULATION STATE
    // ========================================================

    bool automaticEventsEnabled = false;
    bool automaticTrafficEnabled = false;
    bool simulationRunning = false;

    int automaticAircraftCounter = 1;

    std::vector<std::string> activeGraphPath;


    // ========================================================
    // TIMERS
    // ========================================================

    /*
        1 real second = 1 simulation minute at 1x.
    */
    QTimer simulationClockTimer;

    simulationClockTimer.setInterval(
        1000
    );


    /*
        Generate an aircraft approximately every
        6 seconds at 1x.
    */
    QTimer automaticTrafficTimer;

    automaticTrafficTimer.setInterval(
        6000
    );


    /*
        Member 5 starts at roughly 15 seconds.
    */
    eventManager.setAutomaticInterval(
        15000
    );


    // ========================================================
    // GRAPH NODE-ID HELPERS
    // ========================================================

    auto gateNodeId =
        [](int gate)
    {
        return gate;
    };


    auto gateTaxiNodeId =
        [](int gate)
    {
        return 100 + gate;
    };


    const int NORTH_WEST = 201;
    const int NORTH_CENTER = 202;
    const int NORTH_EAST = 203;

    const int SOUTH_WEST = 211;
    const int SOUTH_CENTER = 212;
    const int SOUTH_EAST = 213;


    auto runwayEntranceNodeId =
        [](int runwayId)
    {
        return
            1000 +
            runwayId * 10 +
            1;
    };


    auto runwayExitNodeId =
        [](int runwayId)
    {
        return
            1000 +
            runwayId * 10 +
            2;
    };


    auto runwayLeftTaxiNodeId =
        [](int runwayId)
    {
        return
            1000 +
            runwayId * 10 +
            3;
    };


    auto runwayRightTaxiNodeId =
        [](int runwayId)
    {
        return
            1000 +
            runwayId * 10 +
            4;
    };


    // ========================================================
    // RUNWAY Y POSITION
    // ========================================================

    auto getRunwayY =
        [](int runwayId,
           int runwayCount) -> qreal
    {
        if (runwayCount <= 1)
        {
            return 0.0;
        }


        const qreal startY = -150.0;

        const qreal spacing =
            380.0 /
            static_cast<qreal>(
                runwayCount - 1
            );


        return
            startY +
            (
                runwayId - 1
            ) * spacing;
    };


    // ========================================================
    // BUILD AIRPORT GRAPH
    // ========================================================

    auto buildAirportGraph =
        [&](int runwayCount)
    {
        airportGraph.clear();


        // ====================================================
        // GATES
        // ====================================================

        for (
            int gate = 1;
            gate <= 8;
            ++gate
        )
        {
            const double gateX =
                -320.0 +
                (gate - 1) * 90.0;


            airportGraph.addNode(
                gateNodeId(gate),

                "Gate " +
                    std::to_string(gate),

                NodeType::Gate,

                gateX,
                -310.0
            );


            airportGraph.addNode(
                gateTaxiNodeId(gate),

                "Gate Taxi " +
                    std::to_string(gate),

                NodeType::Taxiway,

                gateX,
                -230.0
            );


            airportGraph.addEdge(
                gateNodeId(gate),
                gateTaxiNodeId(gate),
                80.0,
                true
            );
        }


        // ====================================================
        // NORTH TAXIWAY
        // ====================================================

        airportGraph.addNode(
            NORTH_WEST,
            "North Taxi West",
            NodeType::Taxiway,
            -360.0,
            -230.0
        );


        airportGraph.addNode(
            NORTH_CENTER,
            "North Taxi Center",
            NodeType::Taxiway,
            0.0,
            -230.0
        );


        airportGraph.addNode(
            NORTH_EAST,
            "North Taxi East",
            NodeType::Taxiway,
            360.0,
            -230.0
        );


        // ====================================================
        // SOUTH TAXIWAY
        // ====================================================

        airportGraph.addNode(
            SOUTH_WEST,
            "South Taxi West",
            NodeType::Taxiway,
            -360.0,
            250.0
        );


        airportGraph.addNode(
            SOUTH_CENTER,
            "South Taxi Center",
            NodeType::Taxiway,
            0.0,
            250.0
        );


        airportGraph.addNode(
            SOUTH_EAST,
            "South Taxi East",
            NodeType::Taxiway,
            360.0,
            250.0
        );


        // ====================================================
        // NORTH TAXIWAY CHAIN
        // ====================================================

        std::vector<int> northTaxiNodes;

        northTaxiNodes.push_back(
            NORTH_WEST
        );


        for (
            int gate = 1;
            gate <= 8;
            ++gate
        )
        {
            northTaxiNodes.push_back(
                gateTaxiNodeId(gate)
            );
        }


        northTaxiNodes.push_back(
            NORTH_CENTER
        );

        northTaxiNodes.push_back(
            NORTH_EAST
        );


        std::sort(
            northTaxiNodes.begin(),
            northTaxiNodes.end(),

            [&](int a, int b)
            {
                const auto nodeA =
                    airportGraph.getNode(a);

                const auto nodeB =
                    airportGraph.getNode(b);


                if (!nodeA || !nodeB)
                {
                    return a < b;
                }


                return
                    nodeA->x <
                    nodeB->x;
            }
        );


        for (
            size_t i = 0;
            i + 1 < northTaxiNodes.size();
            ++i
        )
        {
            const auto nodeA =
                airportGraph.getNode(
                    northTaxiNodes[i]
                );


            const auto nodeB =
                airportGraph.getNode(
                    northTaxiNodes[i + 1]
                );


            if (!nodeA || !nodeB)
            {
                continue;
            }


            airportGraph.addEdge(
                nodeA->id,
                nodeB->id,

                distanceBetween(
                    nodeA->x,
                    nodeA->y,
                    nodeB->x,
                    nodeB->y
                ),

                true
            );
        }


        // ====================================================
        // SOUTH TAXIWAY CONNECTIONS
        // ====================================================

        airportGraph.addEdge(
            SOUTH_WEST,
            SOUTH_CENTER,
            360.0,
            true
        );


        airportGraph.addEdge(
            SOUTH_CENTER,
            SOUTH_EAST,
            360.0,
            true
        );


        // ====================================================
        // CENTER VERTICAL TAXIWAY
        // ====================================================

        airportGraph.addEdge(
            NORTH_CENTER,
            SOUTH_CENTER,
            480.0,
            true
        );


        // ====================================================
        // RUNWAY GRAPH
        // ====================================================

        std::vector<int> westVerticalNodes;
        std::vector<int> eastVerticalNodes;


        westVerticalNodes.push_back(
            NORTH_WEST
        );

        eastVerticalNodes.push_back(
            NORTH_EAST
        );


        for (
            int runwayId = 1;
            runwayId <= runwayCount;
            ++runwayId
        )
        {
            const double runwayY =
                getRunwayY(
                    runwayId,
                    runwayCount
                );


            airportGraph.addNode(
                runwayEntranceNodeId(
                    runwayId
                ),

                "Runway " +
                    std::to_string(runwayId) +
                    " Entrance",

                NodeType::RunwayEntrance,

                -375.0,
                runwayY
            );


            airportGraph.addNode(
                runwayExitNodeId(
                    runwayId
                ),

                "Runway " +
                    std::to_string(runwayId) +
                    " Exit",

                NodeType::RunwayExit,

                375.0,
                runwayY
            );


            airportGraph.addNode(
                runwayLeftTaxiNodeId(
                    runwayId
                ),

                "Runway " +
                    std::to_string(runwayId) +
                    " West Taxi",

                NodeType::Taxiway,

                -360.0,
                runwayY
            );


            airportGraph.addNode(
                runwayRightTaxiNodeId(
                    runwayId
                ),

                "Runway " +
                    std::to_string(runwayId) +
                    " East Taxi",

                NodeType::Taxiway,

                360.0,
                runwayY
            );


            airportGraph.addEdge(
                runwayLeftTaxiNodeId(
                    runwayId
                ),

                runwayEntranceNodeId(
                    runwayId
                ),

                15.0,
                true
            );


            airportGraph.addEdge(
                runwayRightTaxiNodeId(
                    runwayId
                ),

                runwayExitNodeId(
                    runwayId
                ),

                15.0,
                true
            );


            westVerticalNodes.push_back(
                runwayLeftTaxiNodeId(
                    runwayId
                )
            );


            eastVerticalNodes.push_back(
                runwayRightTaxiNodeId(
                    runwayId
                )
            );
        }


        westVerticalNodes.push_back(
            SOUTH_WEST
        );


        eastVerticalNodes.push_back(
            SOUTH_EAST
        );


        // ====================================================
        // CONNECT VERTICAL TAXIWAYS
        // ====================================================

        auto connectVerticalNodes =
            [&](std::vector<int>& nodes)
        {
            std::sort(
                nodes.begin(),
                nodes.end(),

                [&](int a, int b)
                {
                    const auto nodeA =
                        airportGraph.getNode(a);

                    const auto nodeB =
                        airportGraph.getNode(b);


                    if (!nodeA || !nodeB)
                    {
                        return a < b;
                    }


                    return
                        nodeA->y <
                        nodeB->y;
                }
            );


            for (
                size_t i = 0;
                i + 1 < nodes.size();
                ++i
            )
            {
                const auto nodeA =
                    airportGraph.getNode(
                        nodes[i]
                    );


                const auto nodeB =
                    airportGraph.getNode(
                        nodes[i + 1]
                    );


                if (!nodeA || !nodeB)
                {
                    continue;
                }


                airportGraph.addEdge(
                    nodeA->id,
                    nodeB->id,

                    distanceBetween(
                        nodeA->x,
                        nodeA->y,
                        nodeB->x,
                        nodeB->y
                    ),

                    true
                );
            }
        };


        connectVerticalNodes(
            westVerticalNodes
        );


        connectVerticalNodes(
            eastVerticalNodes
        );
    };


    // ========================================================
    // GRAPH PATH → ANIMATION POINTS
    // ========================================================

    auto graphPathToPoints =
        [&](const std::vector<int>& nodePath)
    {
        QVector<QPointF> points;


        for (int nodeId : nodePath)
        {
            const auto node =
                airportGraph.getNode(
                    nodeId
                );


            if (!node)
            {
                continue;
            }


            points.append(
                QPointF(
                    node->x,
                    node->y
                )
            );
        }


        return points;
    };


    // ========================================================
    // MEMBER 6 REFRESH
    // ========================================================

    auto refreshMember6 =
        [&]()
    {
        // ====================================================
        // PRIORITY QUEUE SNAPSHOT
        // ====================================================

        std::vector<
            VisualizerData::HeapEntry
        > heapEntries;


        const std::vector<Aircraft> priorityOrder =
            controller
                .getScheduler()
                .getPriorityOrder();


        for (
            const Aircraft& aircraft :
            priorityOrder
        )
        {
            VisualizerData::HeapEntry entry;


            entry.flightId =
                aircraft.flightId;


            entry.priorityScore =
                aircraft.priorityScore;


            entry.emergency =
                aircraft.emergency;


            entry.operation =
                aircraft.type ==
                        FlightType::Landing
                    ? "Landing"
                    : "Takeoff";


            heapEntries.push_back(
                entry
            );
        }


        dataStructureVisualizer
            ->updateHeap(
                heapEntries
            );


        // ====================================================
        // GRAPH SNAPSHOT
        // ====================================================

        std::vector<
            VisualizerData::GraphNode
        > visualNodes;


        const std::vector<GraphNode>
            graphNodes =
                airportGraph.getAllNodes();


        for (
            const GraphNode& node :
            graphNodes
        )
        {
            VisualizerData::GraphNode visualNode;


            visualNode.id =
                std::to_string(
                    node.id
                );


            visualNode.label =
                node.name;


            visualNode.type =
                nodeTypeToString(
                    node.type
                );


            visualNode.x =
                node.x;


            visualNode.y =
                node.y;


            visualNodes.push_back(
                visualNode
            );
        }


        std::vector<
            VisualizerData::GraphEdge
        > visualEdges;


        const std::vector<GraphEdge>
            graphEdges =
                airportGraph.getAllEdges();


        for (
            const GraphEdge& edge :
            graphEdges
        )
        {
            VisualizerData::GraphEdge visualEdge;


            visualEdge.fromNodeId =
                std::to_string(
                    edge.fromNodeId
                );


            visualEdge.toNodeId =
                std::to_string(
                    edge.toNodeId
                );


            visualEdge.weight =
                edge.weight;


            visualEdges.push_back(
                visualEdge
            );
        }


        dataStructureVisualizer
            ->updateGraph(
                visualNodes,
                visualEdges,
                activeGraphPath
            );


        // ====================================================
        // FIFO QUEUE VIEW
        // ====================================================

        /*
            There is no fake FIFO scheduling structure.

            Actual scheduling uses priority_queue.
        */
        dataStructureVisualizer
            ->updateQueue(
                {}
            );


        // ====================================================
        // UNORDERED_MAP LOOKUP VIEW
        // ====================================================

        std::vector<
            VisualizerData::LookupEntry
        > lookupEntries;


        const std::vector<Aircraft>
            allAircraft =
                controller
                    .getScheduler()
                    .getAllAircraft();


        for (
            const Aircraft& aircraft :
            allAircraft
        )
        {
            VisualizerData::LookupEntry entry;


            entry.flightId =
                aircraft.flightId;


            entry.description =
                (
                    aircraft.type ==
                            FlightType::Landing
                        ? "Landing"
                        : "Takeoff"
                )
                +
                std::string(" | Status: ")
                +
                aircraftStatusToString(
                    aircraft.status
                )
                +
                " | Priority: "
                +
                std::to_string(
                    aircraft.priorityScore
                )
                +
                " | Fuel: "
                +
                std::to_string(
                    aircraft.fuelLevel
                )
                +
                "%";


            lookupEntries.push_back(
                entry
            );
        }


        dataStructureVisualizer
            ->updateHashView(
                lookupEntries
            );


        // ====================================================
        // STATISTICS
        // ====================================================

        VisualizerStats::StatisticsSnapshot stats;


        stats.currentWaitingAircraft =
            static_cast<int>(
                priorityOrder.size()
            );


        stats.totalLanded =
            controller.getTotalLanded();


        stats.totalDeparted =
            controller.getTotalDeparted();


        stats.emergenciesHandled =
            controller
                .getEmergenciesHandled();


        stats.averageWaitingTimeMinutes =
            controller
                .getAverageWaitingTime();


        stats.totalProcessedAircraft =
            stats.totalLanded +
            stats.totalDeparted;


        const std::vector<Runway>& runways =
            controller
                .getScheduler()
                .getRunways();


        int activeRunways = 0;
        int occupiedRunways = 0;


        for (
            const Runway& runway :
            runways
        )
        {
            if (
                runway.status ==
                    RunwayStatus::Available ||
                runway.status ==
                    RunwayStatus::Occupied
            )
            {
                ++activeRunways;
            }


            if (
                runway.status ==
                RunwayStatus::Occupied
            )
            {
                ++occupiedRunways;
            }
        }


        stats.activeRunways =
            activeRunways;


        if (activeRunways > 0)
        {
            stats.runwayUtilizationPercent =
                (
                    static_cast<double>(
                        occupiedRunways
                    )
                    /
                    static_cast<double>(
                        activeRunways
                    )
                )
                * 100.0;
        }
        else
        {
            stats.runwayUtilizationPercent =
                0.0;
        }


        statisticsPanel
            ->updateStatistics(
                stats
            );
    };


    // ========================================================
    // EVENT MANAGER ACTIVE IDs
    // ========================================================

    auto refreshEventEntities =
        [&]()
    {
        QStringList flightIds;


        const std::vector<Aircraft>
            aircraftList =
                controller
                    .getScheduler()
                    .getAllAircraft();


        for (
            const Aircraft& aircraft :
            aircraftList
        )
        {
            flightIds.append(
                QString::fromStdString(
                    aircraft.flightId
                )
            );
        }


        eventManager.setActiveFlightIds(
            flightIds
        );


        QList<int> runwayIds;


        const std::vector<Runway>& runways =
            controller
                .getScheduler()
                .getRunways();


        for (
            const Runway& runway :
            runways
        )
        {
            runwayIds.append(
                runway.id
            );
        }


        eventManager.setValidRunwayIds(
            runwayIds
        );
    };


    // ========================================================
    // REFRESH ENTIRE GUI
    // ========================================================

    auto refreshDashboard =
        [&]()
    {
        const std::vector<Aircraft> priorityOrder =
            controller
                .getScheduler()
                .getPriorityOrder();


        const std::vector<Runway>& runways =
            controller
                .getScheduler()
                .getRunways();


        window.updateAircraftList(
            priorityOrder
        );


        window.updateRunwayList(
            runways
        );


        window.updateStatistics(
            static_cast<int>(
                priorityOrder.size()
            ),

            controller.getTotalLanded(),

            controller.getTotalDeparted(),

            controller.getEmergenciesHandled(),

            controller.getAverageWaitingTime()
        );


        refreshEventEntities();

        refreshMember6();
    };


    // ========================================================
    // GATE SELECTION
    // ========================================================

    auto chooseGate =
        [](const Aircraft& aircraft)
    {
        int seed = 0;


        for (char c : aircraft.flightId)
        {
            seed +=
                static_cast<
                    unsigned char
                >(c);
        }


        return
            (seed % 8) + 1;
    };


    // ========================================================
    // ANIMATE ONE AIRCRAFT
    // ========================================================

    auto animateAircraft =
        [&](const Aircraft& aircraft)
    {
        const QString flightId =
            QString::fromStdString(
                aircraft.flightId
            );


        /*
            Don't create duplicate graphics.
        */
        if (
            animationController.aircraft(
                flightId
            ) != nullptr
        )
        {
            return;
        }


        if (
            !animationController.addAircraft(
                aircraft
            )
        )
        {
            return;
        }


        const int runwayId =
            aircraft.assignedRunway;


        const int runwayCount =
            static_cast<int>(
                controller
                    .getScheduler()
                    .getRunways()
                    .size()
            );


        if (
            runwayId <= 0 ||
            runwayCount <= 0
        )
        {
            animationController
                .removeAircraft(
                    flightId
                );

            return;
        }


        const qreal runwayY =
            getRunwayY(
                runwayId,
                runwayCount
            );


        const int gate =
            chooseGate(
                aircraft
            );


        QVector<QPointF> path;

        std::vector<int> nodePath;


        // ====================================================
        // LANDING
        // ====================================================

        if (
            aircraft.type ==
            FlightType::Landing
        )
        {
            /*
                Aircraft approaches from outside airport.
            */
            path.append(
                QPointF(
                    -650.0,
                    runwayY
                )
            );


            /*
                Runway threshold.
            */
            path.append(
                QPointF(
                    -375.0,
                    runwayY
                )
            );


            /*
                Runway center.
            */
            path.append(
                QPointF(
                    0.0,
                    runwayY
                )
            );


            /*
                Runway exit.
            */
            path.append(
                QPointF(
                    375.0,
                    runwayY
                )
            );


            /*
                Real weighted shortest path from
                runway exit to gate.
            */
            nodePath =
                PathFinder
                    ::findPathDijkstra(
                        airportGraph,

                        runwayExitNodeId(
                            runwayId
                        ),

                        gateNodeId(
                            gate
                        )
                    );


            if (nodePath.empty())
            {
                window.addEventLogEntry(
                    QString(
                        "No taxi route found for %1."
                    )
                        .arg(
                            flightId
                        ),

                    "ERROR"
                );


                animationController
                    .removeAircraft(
                        flightId
                    );


                return;
            }


            const QVector<QPointF> taxiPoints =
                graphPathToPoints(
                    nodePath
                );


            /*
                Skip first node because runway exit
                is already in animation path.
            */
            for (
                int i = 1;
                i < taxiPoints.size();
                ++i
            )
            {
                path.append(
                    taxiPoints[i]
                );
            }


            animationController
                .setPath(
                    flightId,
                    path
                );


            animationController
                .setRunwayWaypoint(
                    flightId,
                    1
                );
        }


        // ====================================================
        // TAKEOFF
        // ====================================================

        else
        {
            /*
                Real Dijkstra route from gate to
                assigned runway entrance.
            */
            nodePath =
                PathFinder
                    ::findPathDijkstra(
                        airportGraph,

                        gateNodeId(
                            gate
                        ),

                        runwayEntranceNodeId(
                            runwayId
                        )
                    );


            if (nodePath.empty())
            {
                window.addEventLogEntry(
                    QString(
                        "No taxi route found for %1."
                    )
                        .arg(
                            flightId
                        ),

                    "ERROR"
                );


                animationController
                    .removeAircraft(
                        flightId
                    );


                return;
            }


            path =
                graphPathToPoints(
                    nodePath
                );


            const int runwayWaypoint =
                path.size() - 1;


            /*
                Accelerate along runway.
            */
            path.append(
                QPointF(
                    0.0,
                    runwayY
                )
            );


            path.append(
                QPointF(
                    375.0,
                    runwayY
                )
            );


            /*
                Leave scene.
            */
            path.append(
                QPointF(
                    650.0,
                    runwayY
                )
            );


            animationController
                .setPath(
                    flightId,
                    path
                );


            animationController
                .setRunwayWaypoint(
                    flightId,
                    runwayWaypoint
                );
        }


        // ====================================================
        // UPDATE ACTIVE GRAPH PATH VISUALIZATION
        // ====================================================

        activeGraphPath.clear();


        for (int nodeId : nodePath)
        {
            activeGraphPath.push_back(
                std::to_string(
                    nodeId
                )
            );
        }


        refreshMember6();


        // ====================================================
        // VISUAL EMERGENCY STATE
        // ====================================================

        animationController
            .setEmergency(
                flightId,
                aircraft.emergency
            );


        // ====================================================
        // BEGIN MOVEMENT
        // ====================================================

        animationController
            .startAircraft(
                flightId
            );


        window.addEventLogEntry(
            QString(
                "%1 following Dijkstra route "
                "to/from Runway %2."
            )
                .arg(
                    flightId
                )
                .arg(
                    runwayId
                ),

            aircraft.emergency
                ? "EMERGENCY"
                : "INFO"
        );
    };


    // ========================================================
    // ANIMATE ALL CURRENT RUNWAY ASSIGNMENTS
    // ========================================================

    auto animateAssignedAircraft =
        [&]()
    {
        const std::vector<Runway>& runways =
            controller
                .getScheduler()
                .getRunways();


        for (
            const Runway& runway :
            runways
        )
        {
            if (
                runway.status !=
                    RunwayStatus::Occupied ||
                runway.currentAircraft.empty()
            )
            {
                continue;
            }


            Aircraft* aircraft =
                controller
                    .getScheduler()
                    .getAircraft(
                        runway.currentAircraft
                    );


            if (aircraft != nullptr)
            {
                animateAircraft(
                    *aircraft
                );
            }
        }
    };


    // ========================================================
    // SPEED SETTINGS
    // ========================================================

    auto applySimulationSpeed =
        [&](double speed)
    {
        if (speed <= 0.0)
        {
            speed = 1.0;
        }


        // ----------------------------------------------------
        // Aircraft animation speed
        // ----------------------------------------------------

        animationController
            .setSpeedMultiplier(
                speed
            );


        // ----------------------------------------------------
        // Simulation clock speed
        // ----------------------------------------------------

        const int clockInterval =
            static_cast<int>(
                1000.0 / speed
            );


        simulationClockTimer.setInterval(
            std::max(
                100,
                clockInterval
            )
        );


        // ----------------------------------------------------
        // Automatic traffic generation speed
        // ----------------------------------------------------

        const int trafficInterval =
            static_cast<int>(
                6000.0 / speed
            );


        automaticTrafficTimer.setInterval(
            std::max(
                1000,
                trafficInterval
            )
        );


        // ----------------------------------------------------
        // Automatic event speed
        // ----------------------------------------------------

        const int eventInterval =
            static_cast<int>(
                15000.0 / speed
            );


        eventManager
            .setAutomaticInterval(
                std::max(
                    1000,
                    eventInterval
                )
            );
    };


    // ========================================================
    // MEMBER 5 EVENT LOG
    // ========================================================

    QObject::connect(
        &eventManager,
        &EventManager::eventLogged,

        [&](const QString& message)
        {
            window.addEventLogEntry(
                message,
                "INFO"
            );
        }
    );


    QObject::connect(
        &eventManager,
        &EventManager::eventRejected,

        [&](const QString& reason)
        {
            window.addEventLogEntry(
                QString(
                    "Event rejected: %1"
                )
                    .arg(
                        reason
                    ),

                "ERROR"
            );
        }
    );


    // ========================================================
    // MEMBER 5 AIRCRAFT EVENTS
    // ========================================================

    QObject::connect(
        &eventManager,
        &EventManager::aircraftStateChanged,

        [&](const QString& flightId,
            EventType eventType,
            int value)
        {
            const std::string id =
                flightId.toStdString();


            Aircraft* aircraft =
                controller
                    .getScheduler()
                    .getAircraft(
                        id
                    );


            if (aircraft == nullptr)
            {
                window.addEventLogEntry(
                    QString(
                        "Event target %1 is "
                        "no longer active."
                    )
                        .arg(
                            flightId
                        ),

                    "WARNING"
                );


                refreshDashboard();

                return;
            }


            switch (eventType)
            {
                // ============================================
                // EMERGENCY
                // ============================================

                case EventType::EmergencyDeclared:
                {
                    if (
                        aircraft->status ==
                            AircraftStatus::Waiting ||
                        aircraft->status ==
                            AircraftStatus::Emergency
                    )
                    {
                        controller
                            .declareEmergency(
                                id
                            );
                    }
                    else
                    {
                        aircraft->emergency =
                            true;
                    }


                    animationController
                        .setEmergency(
                            flightId,
                            true
                        );


                    break;
                }


                // ============================================
                // FUEL CHANGE
                // ============================================

                case EventType::FuelChanged:
                {
                    controller
                        .updateFuel(
                            id,
                            value
                        );

                    break;
                }


                // ============================================
                // TECHNICAL ISSUE
                // ============================================

                case EventType::TechnicalIssue:
                {
                    /*
                        Waiting aircraft gets emergency
                        priority.

                        Already assigned aircraft gets
                        emergency visual status.
                    */
                    if (
                        aircraft->status ==
                            AircraftStatus::Waiting ||
                        aircraft->status ==
                            AircraftStatus::Emergency
                    )
                    {
                        controller
                            .declareEmergency(
                                id
                            );
                    }
                    else
                    {
                        aircraft->emergency =
                            true;
                    }


                    animationController
                        .setEmergency(
                            flightId,
                            true
                        );


                    break;
                }


                // ============================================
                // DELAY
                // ============================================

                case EventType::FlightDelayed:
                {
                    controller
                        .updateDelay(
                            id,
                            value
                        );

                    break;
                }


                // ============================================
                // CANCELLATION
                // ============================================

                case EventType::FlightCancelled:
                {
                    animationController
                        .removeAircraft(
                            flightId
                        );


                    controller
                        .cancelAircraft(
                            id
                        );


                    controller
                        .scheduleAvailableRunways();


                    break;
                }


                default:
                    break;
            }


            refreshDashboard();

            animateAssignedAircraft();
        }
    );


    // ========================================================
    // MEMBER 5 RUNWAY EVENTS
    // ========================================================

    QObject::connect(
        &eventManager,
        &EventManager::runwayStateChanged,

        [&](int runwayId,
            EventType eventType)
        {
            bool success = false;


            switch (eventType)
            {
                case EventType::RunwayClosed:
                {
                    success =
                        controller
                            .closeRunway(
                                runwayId
                            );

                    break;
                }


                case EventType::RunwayOpened:
                {
                    success =
                        controller
                            .openRunway(
                                runwayId
                            );

                    break;
                }


                case EventType::MaintenanceStarted:
                {
                    success =
                        controller
                            .startMaintenance(
                                runwayId
                            );

                    break;
                }


                case EventType::MaintenanceFinished:
                {
                    success =
                        controller
                            .finishMaintenance(
                                runwayId
                            );

                    break;
                }


                default:
                    break;
            }


            if (!success)
            {
                window.addEventLogEntry(
                    QString(
                        "Runway %1 state change "
                        "could not be applied."
                    )
                        .arg(
                            runwayId
                        ),

                    "WARNING"
                );
            }


            /*
                If runway became usable, try assigning
                another waiting aircraft.
            */
            controller
                .scheduleAvailableRunways();


            refreshDashboard();

            animateAssignedAircraft();
        }
    );


    // ========================================================
    // MEMBER 5 WEATHER EVENTS
    // ========================================================

    QObject::connect(
        &eventManager,
        &EventManager::weatherChanged,

        [&](EventType weatherType)
        {
            std::vector<Runway>& runways =
                controller
                    .getScheduler()
                    .getRunways();


            // ================================================
            // CLEAR / LIGHT RAIN
            // ================================================

            if (
                weatherType ==
                    EventType::WeatherClear ||
                weatherType ==
                    EventType::Rain
            )
            {
                for (
                    Runway& runway :
                    runways
                )
                {
                    if (
                        runway.status ==
                        RunwayStatus
                            ::WeatherRestricted
                    )
                    {
                        controller
                            .setWeatherRestriction(
                                runway.id,
                                false
                            );
                    }
                }
            }


            // ================================================
            // HEAVY RAIN
            // ================================================

            else if (
                weatherType ==
                EventType::HeavyRain
            )
            {
                for (
                    Runway& runway :
                    runways
                )
                {
                    if (
                        runway.status ==
                        RunwayStatus::Available
                    )
                    {
                        controller
                            .setWeatherRestriction(
                                runway.id,
                                true
                            );

                        break;
                    }
                }
            }


            // ================================================
            // LOW VISIBILITY
            // ================================================

            else if (
                weatherType ==
                EventType::LowVisibility
            )
            {
                for (
                    Runway& runway :
                    runways
                )
                {
                    if (
                        runway.status ==
                            RunwayStatus::Available &&
                        runway.id % 2 == 0
                    )
                    {
                        controller
                            .setWeatherRestriction(
                                runway.id,
                                true
                            );
                    }
                }
            }


            // ================================================
            // STORM
            // ================================================

            else if (
                weatherType ==
                EventType::Storm
            )
            {
                for (
                    Runway& runway :
                    runways
                )
                {
                    if (
                        runway.status ==
                        RunwayStatus::Available
                    )
                    {
                        controller
                            .setWeatherRestriction(
                                runway.id,
                                true
                            );
                    }
                }
            }


            controller
                .scheduleAvailableRunways();


            refreshDashboard();

            animateAssignedAircraft();
        }
    );


    // ========================================================
    // AUTOMATIC AIRCRAFT GENERATOR
    // ========================================================

    QObject::connect(
        &automaticTrafficTimer,
        &QTimer::timeout,

        [&]()
        {
            if (
                !automaticTrafficEnabled ||
                !simulationRunning
            )
            {
                return;
            }


            Aircraft aircraft;


            // ================================================
            // UNIQUE FLIGHT ID
            // ================================================

            aircraft.flightId =
                "AUTO" +
                std::to_string(
                    automaticAircraftCounter++
                );


            // ================================================
            // RANDOM OPERATION
            // ================================================

            aircraft.type =
                QRandomGenerator::global()
                        ->bounded(2) == 0
                    ? FlightType::Landing
                    : FlightType::Takeoff;


            // ================================================
            // FUEL
            // ================================================

            aircraft.fuelLevel =
                QRandomGenerator::global()
                    ->bounded(
                        25,
                        101
                    );


            // ================================================
            // PASSENGERS
            // ================================================

            aircraft.passengerCount =
                QRandomGenerator::global()
                    ->bounded(
                        60,
                        351
                    );


            // ================================================
            // CONNECTING PASSENGERS
            // ================================================

            const int maxConnections =
                std::max(
                    1,
                    aircraft.passengerCount / 3
                );


            aircraft.connectingPassengers =
                QRandomGenerator::global()
                    ->bounded(
                        maxConnections + 1
                    );


            // ================================================
            // DELAY
            // ================================================

            aircraft.delayMinutes =
                QRandomGenerator::global()
                    ->bounded(
                        0,
                        31
                    );


            // ================================================
            // OCCASIONAL EMERGENCY
            // ================================================

            /*
                Roughly 8% chance.

                This keeps emergencies unusual rather
                than making every simulation chaotic.
            */
            aircraft.emergency =
                QRandomGenerator::global()
                    ->bounded(100) < 8;


            aircraft.waitingTime = 0;

            aircraft.priorityScore = 0;

            aircraft.assignedRunway = -1;


            aircraft.status =
                aircraft.emergency
                    ? AircraftStatus::Emergency
                    : AircraftStatus::Waiting;


            // ================================================
            // ADD TO REAL SCHEDULER
            // ================================================

            const bool added =
                controller
                    .addAircraft(
                        aircraft
                    );


            if (!added)
            {
                return;
            }


            window.addEventLogEntry(
                QString(
                    "Automatic traffic generated: "
                    "%1 | %2 | Fuel %3%"
                )
                    .arg(
                        QString::fromStdString(
                            aircraft.flightId
                        )
                    )
                    .arg(
                        aircraft.type ==
                                FlightType::Landing
                            ? "Landing"
                            : "Takeoff"
                    )
                    .arg(
                        aircraft.fuelLevel
                    ),

                aircraft.emergency
                    ? "EMERGENCY"
                    : "INFO"
            );


            // ================================================
            // IMMEDIATELY SCHEDULE IF POSSIBLE
            // ================================================

            controller
                .scheduleAvailableRunways();


            refreshDashboard();

            animateAssignedAircraft();
        }
    );


    // ========================================================
    // SIMULATION CLOCK
    // ========================================================

    QObject::connect(
        &simulationClockTimer,
        &QTimer::timeout,

        [&]()
        {
            if (!simulationRunning)
            {
                return;
            }


            /*
                One tick = one simulation minute.

                Waiting time therefore increases and
                scheduler priority gets recalculated.
            */
            controller.advanceTime(
                1
            );


            /*
                A free runway may now receive a
                reprioritized aircraft.
            */
            controller
                .scheduleAvailableRunways();


            refreshDashboard();

            animateAssignedAircraft();
        }
    );


    // ========================================================
    // AIRPORT SETUP
    // ========================================================

    QObject::connect(
        &window,
        &MainWindow::simulationSetupRequested,

        [&](int runwayCount,
            bool autoTraffic,
            bool autoEvents,
            double initialSpeed)
        {
            // ================================================
            // RESET RUNWAYS
            // ================================================

            const bool success =
                controller
                    .configureRunways(
                        runwayCount
                    );


            if (!success)
            {
                window.addEventLogEntry(
                    "Failed to configure runways.",
                    "ERROR"
                );

                return;
            }


            // ================================================
            // REBUILD GRAPH
            // ================================================

            buildAirportGraph(
                runwayCount
            );


            activeGraphPath.clear();


            // ================================================
            // OPTIONS
            // ================================================

            automaticTrafficEnabled =
                autoTraffic;


            automaticEventsEnabled =
                autoEvents;


            /*
                Setup does not automatically start
                simulation.

                Automatic systems start when START
                is pressed.
            */
            automaticTrafficTimer.stop();

            eventManager.setAutomaticMode(
                false
            );


            // ================================================
            // SPEED
            // ================================================

            applySimulationSpeed(
                initialSpeed
            );


            // ================================================
            // GUI REFRESH
            // ================================================

            refreshDashboard();


            window.addEventLogEntry(
                QString(
                    "Airport configured with "
                    "%1 runway(s) and %2 graph nodes."
                )
                    .arg(
                        runwayCount
                    )
                    .arg(
                        airportGraph
                            .getNodeCount()
                    ),

                "SUCCESS"
            );


            window.addEventLogEntry(
                QString(
                    "Automatic traffic: %1"
                )
                    .arg(
                        automaticTrafficEnabled
                            ? "ENABLED"
                            : "DISABLED"
                    ),

                "INFO"
            );


            window.addEventLogEntry(
                QString(
                    "Automatic events: %1"
                )
                    .arg(
                        automaticEventsEnabled
                            ? "ENABLED"
                            : "DISABLED"
                    ),

                "INFO"
            );
        }
    );


    // ========================================================
    // MANUAL AIRCRAFT
    // ========================================================

    QObject::connect(
        &window,
        &MainWindow::manualAircraftAdded,

        [&](const Aircraft& aircraft)
        {
            const bool success =
                controller
                    .addAircraft(
                        aircraft
                    );


            if (!success)
            {
                window.addEventLogEntry(
                    QString(
                        "Aircraft %1 could not be added. "
                        "Flight ID may already exist."
                    )
                        .arg(
                            QString::fromStdString(
                                aircraft.flightId
                            )
                        ),

                    "ERROR"
                );


                return;
            }


            const Aircraft* storedAircraft =
                controller
                    .getScheduler()
                    .getAircraft(
                        aircraft.flightId
                    );


            if (storedAircraft != nullptr)
            {
                window.addEventLogEntry(
                    QString(
                        "%1 entered scheduler "
                        "with priority score %2."
                    )
                        .arg(
                            QString::fromStdString(
                                storedAircraft
                                    ->flightId
                            )
                        )
                        .arg(
                            storedAircraft
                                ->priorityScore
                        ),

                    storedAircraft->emergency
                        ? "EMERGENCY"
                        : "SUCCESS"
                );
            }


            /*
                If simulation is already running,
                don't require Start to be clicked again.
            */
            if (simulationRunning)
            {
                controller
                    .scheduleAvailableRunways();
            }


            refreshDashboard();


            if (simulationRunning)
            {
                animateAssignedAircraft();
            }
        }
    );


    // ========================================================
    // START SIMULATION
    // ========================================================

    QObject::connect(
        &window,
        &MainWindow::startRequested,

        [&]()
        {
            // ================================================
            // VALIDATION
            // ================================================

            if (
                controller
                    .getScheduler()
                    .getRunways()
                    .empty()
            )
            {
                window.addEventLogEntry(
                    "Configure the airfield before "
                    "starting the simulation.",
                    "ERROR"
                );


                window.setSimulationStatus(
                    "READY"
                );


                return;
            }


            if (
                airportGraph
                    .getNodeCount() == 0
            )
            {
                window.addEventLogEntry(
                    "Airport graph is not configured.",
                    "ERROR"
                );


                return;
            }


            // ================================================
            // START STATE
            // ================================================

            simulationRunning =
                true;


            simulationClockTimer.start();


            if (automaticTrafficEnabled)
            {
                automaticTrafficTimer.start();
            }


            if (automaticEventsEnabled)
            {
                eventManager
                    .setAutomaticMode(
                        true
                    );
            }


            // ================================================
            // INITIAL SCHEDULING
            // ================================================

            const int assigned =
                controller
                    .scheduleAvailableRunways();


            window.addEventLogEntry(
                QString(
                    "Simulation started. "
                    "%1 aircraft assigned."
                )
                    .arg(
                        assigned
                    ),

                "SUCCESS"
            );


            refreshDashboard();

            animateAssignedAircraft();
        }
    );


    // ========================================================
    // AIRCRAFT REACHED RUNWAY
    // ========================================================

    QObject::connect(
        &animationController,
        &AnimationController::aircraftReachedRunway,

        [&](const QString& flightId)
        {
            window.addEventLogEntry(
                QString(
                    "%1 reached assigned runway."
                )
                    .arg(
                        flightId
                    ),

                "INFO"
            );
        }
    );


    // ========================================================
    // AIRCRAFT FINISHED MOVEMENT
    // ========================================================

    QObject::connect(
        &animationController,
        &AnimationController::aircraftAnimationFinished,

        [&](const QString& flightId)
        {
            const std::string id =
                flightId.toStdString();


            Aircraft* aircraft =
                controller
                    .getScheduler()
                    .getAircraft(
                        id
                    );


            /*
                Aircraft may have been cancelled by
                an event while moving.
            */
            if (aircraft == nullptr)
            {
                animationController
                    .removeAircraft(
                        flightId
                    );


                refreshDashboard();

                return;
            }


            const FlightType completedType =
                aircraft->type;


            // ================================================
            // COMPLETE OPERATION
            // ================================================

            const bool success =
                controller
                    .completeAircraft(
                        id
                    );


            animationController
                .removeAircraft(
                    flightId
                );


            if (!success)
            {
                window.addEventLogEntry(
                    QString(
                        "Could not complete %1."
                    )
                        .arg(
                            flightId
                        ),

                    "ERROR"
                );


                refreshDashboard();

                return;
            }


            // ================================================
            // LOG COMPLETION
            // ================================================

            window.addEventLogEntry(
                QString(
                    "%1 completed %2 operation."
                )
                    .arg(
                        flightId
                    )
                    .arg(
                        completedType ==
                                FlightType::Landing
                            ? "landing"
                            : "takeoff"
                    ),

                "SUCCESS"
            );


            // ================================================
            // CLEAR OLD GRAPH HIGHLIGHT
            // ================================================

            activeGraphPath.clear();


            // ================================================
            // USE RELEASED RUNWAY
            // ================================================

            controller
                .scheduleAvailableRunways();


            refreshDashboard();

            animateAssignedAircraft();
        }
    );


    // ========================================================
    // PAUSE
    // ========================================================

    QObject::connect(
        &window,
        &MainWindow::pauseRequested,

        [&]()
        {
            simulationRunning =
                false;


            simulationClockTimer.stop();

            automaticTrafficTimer.stop();


            animationController
                .pauseAll();


            if (automaticEventsEnabled)
            {
                eventManager
                    .setAutomaticMode(
                        false
                    );
            }


            window.addEventLogEntry(
                "Simulation paused.",
                "INFO"
            );
        }
    );


    // ========================================================
    // RESUME
    // ========================================================

    QObject::connect(
        &window,
        &MainWindow::resumeRequested,

        [&]()
        {
            simulationRunning =
                true;


            simulationClockTimer.start();


            if (automaticTrafficEnabled)
            {
                automaticTrafficTimer.start();
            }


            if (automaticEventsEnabled)
            {
                eventManager
                    .setAutomaticMode(
                        true
                    );
            }


            animationController
                .resumeAll();


            window.addEventLogEntry(
                "Simulation resumed.",
                "SUCCESS"
            );
        }
    );


    // ========================================================
    // SPEED CHANGE
    // ========================================================

    QObject::connect(
        &window,
        &MainWindow::speedChanged,

        [&](double speed)
        {
            applySimulationSpeed(
                speed
            );


            window.addEventLogEntry(
                QString(
                    "Simulation speed changed to %1x."
                )
                    .arg(
                        speed,
                        0,
                        'g',
                        3
                    ),

                "INFO"
            );
        }
    );


    // ========================================================
    // INITIAL STATE
    // ========================================================

    refreshDashboard();

    window.show();

    return app.exec();
}