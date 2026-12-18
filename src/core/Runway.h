#pragma once

#include <string>

enum class RunwayStatus
{
    Available,
    Occupied,
    Closed,
    Maintenance,
    WeatherRestricted
};

struct Runway
{
    int id = 0;

    RunwayStatus status = RunwayStatus::Available;

    std::string currentAircraft;

    int maxAircraftSize = 3;

    bool isAvailable() const
    {
        return status == RunwayStatus::Available;
    }
};