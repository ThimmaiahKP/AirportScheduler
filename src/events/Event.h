#pragma once

#include <QDateTime>
#include <QString>

#include <limits>

enum class EventType
{
    EmergencyDeclared,
    FuelChanged,
    TechnicalIssue,
    FlightDelayed,
    FlightCancelled,

    RunwayClosed,
    RunwayOpened,
    MaintenanceStarted,
    MaintenanceFinished,

    WeatherClear,
    Rain,
    HeavyRain,
    LowVisibility,
    Storm
};

struct Event
{
    EventType type = EventType::EmergencyDeclared;

    // Simulation time supplied by the caller (for example, elapsed simulation minutes).
    // This is intentionally separate from occurredAt, which is a wall-clock log timestamp.
    qint64 simulationTime = 0;

    // Wall-clock timestamp used for human-readable event history.
    QDateTime occurredAt = QDateTime::currentDateTime();

    // Empty when the event is not associated with a particular flight.
    QString flightId;

    // -1 when the event is not associated with a particular runway.
    int runwayId = -1;

    // Event-specific numeric value: fuel percentage, delay minutes, etc.
    // Zero is a valid value; consumers should interpret it according to type.
    int value = 0;

    QString details;
};

inline QString eventTypeToString(EventType type)
{
    switch (type)
    {
    case EventType::EmergencyDeclared:  return QStringLiteral("EmergencyDeclared");
    case EventType::FuelChanged:        return QStringLiteral("FuelChanged");
    case EventType::TechnicalIssue:     return QStringLiteral("TechnicalIssue");
    case EventType::FlightDelayed:      return QStringLiteral("FlightDelayed");
    case EventType::FlightCancelled:    return QStringLiteral("FlightCancelled");
    case EventType::RunwayClosed:       return QStringLiteral("RunwayClosed");
    case EventType::RunwayOpened:       return QStringLiteral("RunwayOpened");
    case EventType::MaintenanceStarted: return QStringLiteral("MaintenanceStarted");
    case EventType::MaintenanceFinished:return QStringLiteral("MaintenanceFinished");
    case EventType::WeatherClear:       return QStringLiteral("WeatherClear");
    case EventType::Rain:               return QStringLiteral("Rain");
    case EventType::HeavyRain:          return QStringLiteral("HeavyRain");
    case EventType::LowVisibility:      return QStringLiteral("LowVisibility");
    case EventType::Storm:              return QStringLiteral("Storm");
    }
    return QStringLiteral("UnknownEvent");
}

inline QString eventToLogMessage(const Event& event)
{
    const QString time = event.occurredAt.toString(QStringLiteral("HH:mm:ss"));
    QString subject;

    switch (event.type)
    {
    case EventType::EmergencyDeclared:
        subject = QStringLiteral("%1 declared an emergency").arg(event.flightId);
        break;
    case EventType::FuelChanged:
        subject = QStringLiteral("%1 fuel changed to %2%").arg(event.flightId).arg(event.value);
        break;
    case EventType::TechnicalIssue:
        subject = QStringLiteral("%1 reported a technical issue").arg(event.flightId);
        break;
    case EventType::FlightDelayed:
        subject = QStringLiteral("%1 delayed by %2 minutes").arg(event.flightId).arg(event.value);
        break;
    case EventType::FlightCancelled:
        subject = QStringLiteral("%1 cancelled").arg(event.flightId);
        break;
    case EventType::RunwayClosed:
        subject = QStringLiteral("Runway %1 closed").arg(event.runwayId);
        break;
    case EventType::RunwayOpened:
        subject = QStringLiteral("Runway %1 opened").arg(event.runwayId);
        break;
    case EventType::MaintenanceStarted:
        subject = QStringLiteral("Maintenance started on runway %1").arg(event.runwayId);
        break;
    case EventType::MaintenanceFinished:
        subject = QStringLiteral("Maintenance finished on runway %1").arg(event.runwayId);
        break;
    case EventType::WeatherClear:  subject = QStringLiteral("Weather changed to clear"); break;
    case EventType::Rain:          subject = QStringLiteral("Weather changed to rain"); break;
    case EventType::HeavyRain:     subject = QStringLiteral("Weather changed to heavy rain"); break;
    case EventType::LowVisibility: subject = QStringLiteral("Weather changed to low visibility"); break;
    case EventType::Storm:         subject = QStringLiteral("Weather changed to storm"); break;
    }

    if (!event.details.trimmed().isEmpty())
        subject += QStringLiteral(" — ") + event.details.trimmed();

    return QStringLiteral("%1 %2").arg(time, subject);
}
