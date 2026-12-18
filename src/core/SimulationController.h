#pragma once

#include "Scheduler.h"

#include <string>
#include <vector>

class SimulationController
{
public:
    SimulationController();

    // Simulation setup
    bool configureRunways(int runwayCount);

    // Aircraft management
    bool addAircraft(const Aircraft& aircraft);
    bool cancelAircraft(const std::string& flightId);

    // Dynamic aircraft updates
    bool declareEmergency(const std::string& flightId);
    bool clearEmergency(const std::string& flightId);

    bool updateFuel(
        const std::string& flightId,
        int fuelLevel
    );

    bool updateDelay(
        const std::string& flightId,
        int delayMinutes
    );

    // Simulation time
    void advanceTime(int minutes);

    int getSimulationTime() const;

    // Scheduling
    int scheduleAvailableRunways();

    // Aircraft completion
    bool completeAircraft(const std::string& flightId);

    // Runway operations
    bool closeRunway(int runwayId);
    bool openRunway(int runwayId);

    bool startMaintenance(int runwayId);
    bool finishMaintenance(int runwayId);

    bool setWeatherRestriction(
        int runwayId,
        bool restricted
    );

    // Scheduler access
    Scheduler& getScheduler();
    const Scheduler& getScheduler() const;

    // Completed-aircraft history
    const std::vector<Aircraft>& getCompletedAircraft() const;

    // Statistics
    int getTotalLanded() const;
    int getTotalDeparted() const;
    int getEmergenciesHandled() const;
    int getCompletedCount() const;

    double getAverageWaitingTime() const;

private:
    Scheduler scheduler;

    int simulationTime;

    int totalLanded;
    int totalDeparted;
    int emergenciesHandled;

    long long totalWaitingTime;

    std::vector<Aircraft> completedAircraft;

    Runway* findRunway(int runwayId);

    bool setRunwayStatus(
        int runwayId,
        RunwayStatus status
    );
};