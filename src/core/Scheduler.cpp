#include "Scheduler.h"

#include <algorithm>

Scheduler::Scheduler()
    : nextSequence(0)
{
}

bool Scheduler::addAircraft(const Aircraft& aircraft)
{
    if (aircraft.flightId.empty())
    {
        return false;
    }

    if (aircraftMap.find(aircraft.flightId) != aircraftMap.end())
    {
        return false;
    }

    Aircraft newAircraft = aircraft;

    newAircraft.priorityScore = calculatePriority(newAircraft);

    aircraftMap[newAircraft.flightId] = newAircraft;

    arrivalSequence[newAircraft.flightId] = nextSequence++;

    rebuildPriorityQueue();

    return true;
}

bool Scheduler::removeAircraft(const std::string& flightId)
{
    auto it = aircraftMap.find(flightId);

    if (it == aircraftMap.end())
    {
        return false;
    }

    aircraftMap.erase(it);
    arrivalSequence.erase(flightId);

    rebuildPriorityQueue();

    return true;
}

bool Scheduler::hasAircraft(const std::string& flightId) const
{
    return aircraftMap.find(flightId) != aircraftMap.end();
}

Aircraft* Scheduler::getAircraft(const std::string& flightId)
{
    auto it = aircraftMap.find(flightId);

    if (it == aircraftMap.end())
    {
        return nullptr;
    }

    return &it->second;
}

const Aircraft* Scheduler::getAircraft(const std::string& flightId) const
{
    auto it = aircraftMap.find(flightId);

    if (it == aircraftMap.end())
    {
        return nullptr;
    }

    return &it->second;
}

std::vector<Aircraft> Scheduler::getAllAircraft() const
{
    std::vector<Aircraft> aircraft;

    aircraft.reserve(aircraftMap.size());

    for (const auto& pair : aircraftMap)
    {
        aircraft.push_back(pair.second);
    }

    return aircraft;
}

bool Scheduler::updateFuel(
    const std::string& flightId,
    int fuelLevel
)
{
    Aircraft* aircraft = getAircraft(flightId);

    if (aircraft == nullptr)
    {
        return false;
    }

    fuelLevel = std::clamp(fuelLevel, 0, 100);

    aircraft->fuelLevel = fuelLevel;
    aircraft->priorityScore = calculatePriority(*aircraft);

    rebuildPriorityQueue();

    return true;
}

bool Scheduler::setEmergency(
    const std::string& flightId,
    bool emergency
)
{
    Aircraft* aircraft = getAircraft(flightId);

    if (aircraft == nullptr)
    {
        return false;
    }

    aircraft->emergency = emergency;

    if (emergency)
    {
        aircraft->status = AircraftStatus::Emergency;
    }
    else if (aircraft->status == AircraftStatus::Emergency)
    {
        aircraft->status = AircraftStatus::Waiting;
    }

    aircraft->priorityScore = calculatePriority(*aircraft);

    rebuildPriorityQueue();

    return true;
}

bool Scheduler::updateDelay(
    const std::string& flightId,
    int delayMinutes
)
{
    Aircraft* aircraft = getAircraft(flightId);

    if (aircraft == nullptr)
    {
        return false;
    }

    aircraft->delayMinutes = std::max(0, delayMinutes);
    aircraft->priorityScore = calculatePriority(*aircraft);

    rebuildPriorityQueue();

    return true;
}

bool Scheduler::incrementWaitingTime(
    const std::string& flightId,
    int minutes
)
{
    Aircraft* aircraft = getAircraft(flightId);

    if (aircraft == nullptr)
    {
        return false;
    }

    if (minutes < 0)
    {
        return false;
    }

    aircraft->waitingTime += minutes;
    aircraft->priorityScore = calculatePriority(*aircraft);

    rebuildPriorityQueue();

    return true;
}

int Scheduler::calculatePriority(
    const Aircraft& aircraft
) const
{
    int priority = 0;

    // Emergency aircraft receive the strongest priority boost.
    if (aircraft.emergency)
    {
        priority += 1000;
    }

    /*
        Fuel urgency.

        Lower fuel means greater urgency.

        Examples:
        80% fuel -> +20
        40% fuel -> +60
        10% fuel -> +90
    */
    priority += (100 - std::clamp(aircraft.fuelLevel, 0, 100));

    /*
        Waiting-time contribution.

        This helps prevent starvation.
        Every minute waiting increases priority.
    */
    priority += aircraft.waitingTime * 2;

    /*
        Delay contribution.

        A delayed aircraft gradually becomes more urgent.
    */
    priority += aircraft.delayMinutes;

    /*
        Connecting passenger contribution.

        We intentionally keep this smaller than safety-related
        factors such as emergencies and fuel.
    */
    priority += aircraft.connectingPassengers / 5;

    /*
        Landing aircraft receive a small additional priority.

        This reflects the simplified assumption that an aircraft
        already in the air generally has greater urgency than one
        waiting safely for takeoff.
    */
    if (aircraft.type == FlightType::Landing)
    {
        priority += 20;
    }

    return priority;
}

void Scheduler::recalculateAllPriorities()
{
    for (auto& pair : aircraftMap)
    {
        pair.second.priorityScore =
            calculatePriority(pair.second);
    }

    rebuildPriorityQueue();
}

bool Scheduler::hasWaitingAircraft() const
{
    return !priorityQueue.empty();
}

Aircraft* Scheduler::getNextAircraft()
{
    if (priorityQueue.empty())
    {
        return nullptr;
    }

    const std::string flightId =
        priorityQueue.top().flightId;

    priorityQueue.pop();

    return getAircraft(flightId);
}

const Aircraft* Scheduler::peekNextAircraft() const
{
    if (priorityQueue.empty())
    {
        return nullptr;
    }

    return getAircraft(
        priorityQueue.top().flightId
    );
}

void Scheduler::setRunways(
    const std::vector<Runway>& newRunways
)
{
    runways = newRunways;
}

std::vector<Runway>& Scheduler::getRunways()
{
    return runways;
}

const std::vector<Runway>& Scheduler::getRunways() const
{
    return runways;
}

Runway* Scheduler::findAvailableRunway()
{
    for (Runway& runway : runways)
    {
        if (runway.isAvailable())
        {
            return &runway;
        }
    }

    return nullptr;
}

bool Scheduler::assignNextAircraft()
{
    Runway* runway = findAvailableRunway();

    if (runway == nullptr)
    {
        return false;
    }

    Aircraft* aircraft = getNextAircraft();

    if (aircraft == nullptr)
    {
        return false;
    }

    runway->status = RunwayStatus::Occupied;
    runway->currentAircraft = aircraft->flightId;

    aircraft->assignedRunway = runway->id;

    if (aircraft->type == FlightType::Landing)
    {
        aircraft->status = AircraftStatus::Landing;
    }
    else
    {
        aircraft->status = AircraftStatus::TakingOff;
    }

    return true;
}

std::vector<Aircraft> Scheduler::getPriorityOrder() const
{
    auto queueCopy = priorityQueue;

    std::vector<Aircraft> orderedAircraft;

    while (!queueCopy.empty())
    {
        const QueueEntry& entry = queueCopy.top();

        const Aircraft* aircraft =
            getAircraft(entry.flightId);

        if (aircraft != nullptr)
        {
            orderedAircraft.push_back(*aircraft);
        }

        queueCopy.pop();
    }

    return orderedAircraft;
}

void Scheduler::rebuildPriorityQueue()
{
    priorityQueue = decltype(priorityQueue)();

    for (const auto& pair : aircraftMap)
    {
        const Aircraft& aircraft = pair.second;

        /*
            Only aircraft waiting for scheduling belong
            in the scheduling heap.

            Emergency is also treated as waiting because
            it still requires runway service.
        */
        if (
            aircraft.status != AircraftStatus::Waiting &&
            aircraft.status != AircraftStatus::Emergency
        )
        {
            continue;
        }

        QueueEntry entry;

        entry.flightId = aircraft.flightId;
        entry.priorityScore = aircraft.priorityScore;

        auto sequenceIt =
            arrivalSequence.find(aircraft.flightId);

        if (sequenceIt != arrivalSequence.end())
        {
            entry.sequence = sequenceIt->second;
        }
        else
        {
            entry.sequence = 0;
        }

        priorityQueue.push(entry);
    }
}