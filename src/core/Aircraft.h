#pragma once

#include <string>

enum class FlightType
{
    Landing,
    Takeoff
};

enum class AircraftStatus
{
    Waiting,
    Taxiing,
    Landing,
    TakingOff,
    Completed,
    Emergency,
    Cancelled
};

struct Aircraft
{
    std::string flightId;

    FlightType type = FlightType::Landing;

    int fuelLevel = 100;
    bool emergency = false;

    int passengerCount = 0;
    int connectingPassengers = 0;

    int waitingTime = 0;
    int delayMinutes = 0;

    int priorityScore = 0;

    AircraftStatus status = AircraftStatus::Waiting;

    int assignedRunway = -1;
};