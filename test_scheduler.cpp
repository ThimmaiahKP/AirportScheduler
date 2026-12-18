#include <iostream>

#include "src/core/Scheduler.h"

int main()
{
    Scheduler scheduler;

    Runway runway1;
    runway1.id = 1;

    Runway runway2;
    runway2.id = 2;

    scheduler.setRunways({runway1, runway2});

    Aircraft a1;
    a1.flightId = "AI203";
    a1.type = FlightType::Landing;
    a1.fuelLevel = 60;
    a1.waitingTime = 5;

    Aircraft a2;
    a2.flightId = "EK501";
    a2.type = FlightType::Landing;
    a2.fuelLevel = 80;
    a2.waitingTime = 2;

    Aircraft a3;
    a3.flightId = "6E221";
    a3.type = FlightType::Takeoff;
    a3.fuelLevel = 90;
    a3.waitingTime = 10;

    scheduler.addAircraft(a1);
    scheduler.addAircraft(a2);
    scheduler.addAircraft(a3);

    std::cout << "INITIAL PRIORITY ORDER\n";
    std::cout << "----------------------\n";

    for (const Aircraft& aircraft :
         scheduler.getPriorityOrder())
    {
        std::cout
            << aircraft.flightId
            << " -> "
            << aircraft.priorityScore
            << '\n';
    }

    std::cout << "\nEK501 DECLARES EMERGENCY\n\n";

    scheduler.setEmergency("EK501", true);

    std::cout << "NEW PRIORITY ORDER\n";
    std::cout << "------------------\n";

    for (const Aircraft& aircraft :
         scheduler.getPriorityOrder())
    {
        std::cout
            << aircraft.flightId
            << " -> "
            << aircraft.priorityScore
            << '\n';
    }

    std::cout << "\nRUNWAY ASSIGNMENTS\n";
    std::cout << "------------------\n";

    scheduler.assignNextAircraft();
    scheduler.assignNextAircraft();

    for (const Runway& runway :
         scheduler.getRunways())
    {
        std::cout
            << "Runway "
            << runway.id
            << ": "
            << runway.currentAircraft
            << '\n';
    }

    return 0;
}