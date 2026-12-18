#include "SimulationController.h"

SimulationController::SimulationController()
    : simulationTime(0),
      totalLanded(0),
      totalDeparted(0),
      emergenciesHandled(0),
      totalWaitingTime(0)
{
}

bool SimulationController::configureRunways(int runwayCount)
{
    if (runwayCount < 1 || runwayCount > 8)
    {
        return false;
    }

    std::vector<Runway> runways;

    runways.reserve(runwayCount);

    for (int i = 1; i <= runwayCount; ++i)
    {
        Runway runway;

        runway.id = i;
        runway.status = RunwayStatus::Available;
        runway.currentAircraft.clear();

        runways.push_back(runway);
    }

    scheduler.setRunways(runways);

    return true;
}

bool SimulationController::addAircraft(
    const Aircraft& aircraft
)
{
    return scheduler.addAircraft(aircraft);
}

bool SimulationController::cancelAircraft(
    const std::string& flightId
)
{
    Aircraft* aircraft =
        scheduler.getAircraft(flightId);

    if (aircraft == nullptr)
    {
        return false;
    }

    /*
        If the aircraft already owns a runway,
        release that runway before removing it.
    */
    if (aircraft->assignedRunway != -1)
    {
        Runway* runway =
            findRunway(aircraft->assignedRunway);

        if (runway != nullptr)
        {
            runway->status = RunwayStatus::Available;
            runway->currentAircraft.clear();
        }
    }

    return scheduler.removeAircraft(flightId);
}

bool SimulationController::declareEmergency(
    const std::string& flightId
)
{
    return scheduler.setEmergency(
        flightId,
        true
    );
}

bool SimulationController::clearEmergency(
    const std::string& flightId
)
{
    return scheduler.setEmergency(
        flightId,
        false
    );
}

bool SimulationController::updateFuel(
    const std::string& flightId,
    int fuelLevel
)
{
    return scheduler.updateFuel(
        flightId,
        fuelLevel
    );
}

bool SimulationController::updateDelay(
    const std::string& flightId,
    int delayMinutes
)
{
    return scheduler.updateDelay(
        flightId,
        delayMinutes
    );
}

void SimulationController::advanceTime(int minutes)
{
    if (minutes <= 0)
    {
        return;
    }

    simulationTime += minutes;

    /*
        Take a snapshot first because we do not
        want to modify the unordered_map while
        iterating directly through it.
    */
    const std::vector<Aircraft> aircraftList =
        scheduler.getAllAircraft();

    for (const Aircraft& aircraftSnapshot :
         aircraftList)
    {
        Aircraft* aircraft =
            scheduler.getAircraft(
                aircraftSnapshot.flightId
            );

        if (aircraft == nullptr)
        {
            continue;
        }

        if (
            aircraft->status ==
                AircraftStatus::Waiting ||
            aircraft->status ==
                AircraftStatus::Emergency
        )
        {
            aircraft->waitingTime += minutes;
        }
    }

    /*
        Waiting time affects priority,
        so rebuild priorities after time advances.
    */
    scheduler.recalculateAllPriorities();
}

int SimulationController::getSimulationTime() const
{
    return simulationTime;
}

int SimulationController::scheduleAvailableRunways()
{
    int assignedCount = 0;

    /*
        Continue scheduling while both:
        - an aircraft is waiting
        - a runway is available
    */
    while (
        scheduler.hasWaitingAircraft() &&
        scheduler.findAvailableRunway() != nullptr
    )
    {
        if (!scheduler.assignNextAircraft())
        {
            break;
        }

        ++assignedCount;
    }

    return assignedCount;
}

bool SimulationController::completeAircraft(
    const std::string& flightId
)
{
    Aircraft* aircraft =
        scheduler.getAircraft(flightId);

    if (aircraft == nullptr)
    {
        return false;
    }

    if (aircraft->assignedRunway == -1)
    {
        return false;
    }

    Runway* runway =
        findRunway(aircraft->assignedRunway);

    if (runway == nullptr)
    {
        return false;
    }

    /*
        Save a completed copy before removing
        the live aircraft from Scheduler.
    */
    Aircraft completed = *aircraft;

    completed.status =
        AircraftStatus::Completed;

    if (completed.type == FlightType::Landing)
    {
        ++totalLanded;
    }
    else
    {
        ++totalDeparted;
    }

    if (completed.emergency)
    {
        ++emergenciesHandled;
    }

    totalWaitingTime += completed.waitingTime;

    completedAircraft.push_back(completed);

    /*
        Release runway.
    */
    runway->status = RunwayStatus::Available;
    runway->currentAircraft.clear();

    /*
        Remove aircraft from active scheduling.
    */
    scheduler.removeAircraft(flightId);

    return true;
}

bool SimulationController::closeRunway(int runwayId)
{
    return setRunwayStatus(
        runwayId,
        RunwayStatus::Closed
    );
}

bool SimulationController::openRunway(int runwayId)
{
    return setRunwayStatus(
        runwayId,
        RunwayStatus::Available
    );
}

bool SimulationController::startMaintenance(
    int runwayId
)
{
    return setRunwayStatus(
        runwayId,
        RunwayStatus::Maintenance
    );
}

bool SimulationController::finishMaintenance(
    int runwayId
)
{
    return setRunwayStatus(
        runwayId,
        RunwayStatus::Available
    );
}

bool SimulationController::setWeatherRestriction(
    int runwayId,
    bool restricted
)
{
    if (restricted)
    {
        return setRunwayStatus(
            runwayId,
            RunwayStatus::WeatherRestricted
        );
    }

    return setRunwayStatus(
        runwayId,
        RunwayStatus::Available
    );
}

Scheduler& SimulationController::getScheduler()
{
    return scheduler;
}

const Scheduler&
SimulationController::getScheduler() const
{
    return scheduler;
}

const std::vector<Aircraft>&
SimulationController::getCompletedAircraft() const
{
    return completedAircraft;
}

int SimulationController::getTotalLanded() const
{
    return totalLanded;
}

int SimulationController::getTotalDeparted() const
{
    return totalDeparted;
}

int SimulationController::getEmergenciesHandled() const
{
    return emergenciesHandled;
}

int SimulationController::getCompletedCount() const
{
    return static_cast<int>(
        completedAircraft.size()
    );
}

double SimulationController::getAverageWaitingTime() const
{
    if (completedAircraft.empty())
    {
        return 0.0;
    }

    return static_cast<double>(
        totalWaitingTime
    ) /
    static_cast<double>(
        completedAircraft.size()
    );
}

Runway* SimulationController::findRunway(
    int runwayId
)
{
    std::vector<Runway>& runways =
        scheduler.getRunways();

    for (Runway& runway : runways)
    {
        if (runway.id == runwayId)
        {
            return &runway;
        }
    }

    return nullptr;
}

bool SimulationController::setRunwayStatus(
    int runwayId,
    RunwayStatus status
)
{
    Runway* runway = findRunway(runwayId);

    if (runway == nullptr)
    {
        return false;
    }

    /*
        For now, do not allow an occupied runway
        to be closed/reconfigured while an aircraft
        is actively using it.

        We can make this more advanced later if needed.
    */
    if (
        runway->status == RunwayStatus::Occupied &&
        status != RunwayStatus::Occupied
    )
    {
        return false;
    }

    runway->status = status;

    if (status == RunwayStatus::Available)
    {
        runway->currentAircraft.clear();
    }

    return true;
}