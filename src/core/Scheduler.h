#pragma once

#include "Aircraft.h"
#include "Runway.h"

#include <queue>
#include <string>
#include <unordered_map>
#include <vector>

class Scheduler
{
public:
    Scheduler();

    // Aircraft management
    bool addAircraft(const Aircraft& aircraft);
    bool removeAircraft(const std::string& flightId);

    bool hasAircraft(const std::string& flightId) const;

    Aircraft* getAircraft(const std::string& flightId);
    const Aircraft* getAircraft(const std::string& flightId) const;

    std::vector<Aircraft> getAllAircraft() const;

    // Aircraft updates
    bool updateFuel(const std::string& flightId, int fuelLevel);
    bool setEmergency(const std::string& flightId, bool emergency);
    bool updateDelay(const std::string& flightId, int delayMinutes);
    bool incrementWaitingTime(const std::string& flightId, int minutes);

    // Priority system
    int calculatePriority(const Aircraft& aircraft) const;
    void recalculateAllPriorities();

    // Scheduling
    bool hasWaitingAircraft() const;
    Aircraft* getNextAircraft();
    const Aircraft* peekNextAircraft() const;

    // Runway management
    void setRunways(const std::vector<Runway>& runways);

    std::vector<Runway>& getRunways();
    const std::vector<Runway>& getRunways() const;

    Runway* findAvailableRunway();

    bool assignNextAircraft();

    // Visualization support
    std::vector<Aircraft> getPriorityOrder() const;

private:
    struct QueueEntry
    {
        std::string flightId;
        int priorityScore;
        long long sequence;
    };

    struct QueueCompare
    {
        bool operator()(const QueueEntry& a, const QueueEntry& b) const
        {
            if (a.priorityScore == b.priorityScore)
            {
                // Earlier aircraft wins if priorities are equal.
                return a.sequence > b.sequence;
            }

            return a.priorityScore < b.priorityScore;
        }
    };

    std::unordered_map<std::string, Aircraft> aircraftMap;

    std::priority_queue<
        QueueEntry,
        std::vector<QueueEntry>,
        QueueCompare
    > priorityQueue;

    std::unordered_map<std::string, long long> arrivalSequence;

    std::vector<Runway> runways;

    long long nextSequence;

    void rebuildPriorityQueue();
};