#include <iostream>

#include "src/core/SimulationController.h"

int main()
{
    SimulationController controller;

    if (!controller.configureRunways(2))
    {
        std::cout << "Failed to configure runways.\n";
        return 1;
    }

    Aircraft a1;
    a1.flightId = "AI203";
    a1.type = FlightType::Landing;
    a1.fuelLevel = 60;
    a1.connectingPassengers = 20;

    Aircraft a2;
    a2.flightId = "EK501";
    a2.type = FlightType::Landing;
    a2.fuelLevel = 80;

    Aircraft a3;
    a3.flightId = "6E221";
    a3.type = FlightType::Takeoff;
    a3.fuelLevel = 90;

    controller.addAircraft(a1);
    controller.addAircraft(a2);
    controller.addAircraft(a3);

    std::cout << "INITIAL ORDER\n";
    std::cout << "-------------\n";

    for (const Aircraft& aircraft :
         controller.getScheduler().getPriorityOrder())
    {
        std::cout
            << aircraft.flightId
            << " -> "
            << aircraft.priorityScore
            << '\n';
    }

    std::cout << "\nAdvancing simulation by 5 minutes...\n";

    controller.advanceTime(5);

    std::cout << "\nORDER AFTER WAITING\n";
    std::cout << "-------------------\n";

    for (const Aircraft& aircraft :
         controller.getScheduler().getPriorityOrder())
    {
        std::cout
            << aircraft.flightId
            << " -> "
            << aircraft.priorityScore
            << '\n';
    }

    std::cout << "\nEK501 declares emergency...\n";

    controller.declareEmergency("EK501");

    std::cout << "\nORDER AFTER EMERGENCY\n";
    std::cout << "---------------------\n";

    for (const Aircraft& aircraft :
         controller.getScheduler().getPriorityOrder())
    {
        std::cout
            << aircraft.flightId
            << " -> "
            << aircraft.priorityScore
            << '\n';
    }

    int assignments =
        controller.scheduleAvailableRunways();

    std::cout
        << "\nAircraft assigned: "
        << assignments
        << "\n";

    for (const Runway& runway :
         controller.getScheduler().getRunways())
    {
        std::cout
            << "Runway "
            << runway.id
            << ": "
            << runway.currentAircraft
            << '\n';
    }

    std::cout << "\nCompleting EK501...\n";

    controller.completeAircraft("EK501");

    std::cout
        << "Total landed: "
        << controller.getTotalLanded()
        << '\n';

    std::cout
        << "Emergencies handled: "
        << controller.getEmergenciesHandled()
        << '\n';

    std::cout
        << "Average waiting time: "
        << controller.getAverageWaitingTime()
        << " minutes\n";

    std::cout << "\nScheduling remaining aircraft...\n";

    controller.scheduleAvailableRunways();

    for (const Runway& runway :
         controller.getScheduler().getRunways())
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