#include "EventManager.h"

#include <QSet>
#include <algorithm>

EventManager::EventManager(QObject* parent)
    : QObject(parent)
{
    m_automaticTimer.setInterval(m_automaticIntervalMs);
    connect(&m_automaticTimer, &QTimer::timeout,
            this, &EventManager::generateAutomaticEvent);
}

Event EventManager::makeEvent(EventType type, qint64 simulationTime,
                              const QString& flightId, int runwayId,
                              int value, const QString& details) const
{
    Event event;
    event.type = type;
    event.simulationTime = simulationTime;
    event.occurredAt = QDateTime::currentDateTime();
    event.flightId = flightId.trimmed();
    event.runwayId = runwayId;
    event.value = value;
    event.details = details.trimmed();
    return event;
}

bool EventManager::isAircraftEvent(EventType type)
{
    switch (type)
    {
    case EventType::EmergencyDeclared:
    case EventType::FuelChanged:
    case EventType::TechnicalIssue:
    case EventType::FlightDelayed:
    case EventType::FlightCancelled:
        return true;
    default:
        return false;
    }
}

bool EventManager::isRunwayEvent(EventType type)
{
    switch (type)
    {
    case EventType::RunwayClosed:
    case EventType::RunwayOpened:
    case EventType::MaintenanceStarted:
    case EventType::MaintenanceFinished:
        return true;
    default:
        return false;
    }
}

bool EventManager::isWeatherEvent(EventType type)
{
    switch (type)
    {
    case EventType::WeatherClear:
    case EventType::Rain:
    case EventType::HeavyRain:
    case EventType::LowVisibility:
    case EventType::Storm:
        return true;
    default:
        return false;
    }
}

bool EventManager::validateEvent(const Event& event, QString* reason) const
{
    const auto reject = [reason](const QString& message) {
        if (reason)
            *reason = message;
        return false;
    };

    if (event.simulationTime < 0)
        return reject(QStringLiteral("Simulation time cannot be negative."));

    if (isAircraftEvent(event.type))
    {
        if (event.flightId.trimmed().isEmpty())
            return reject(QStringLiteral("Aircraft events require a non-empty flight ID."));

        if (event.type == EventType::FuelChanged && (event.value < 0 || event.value > 100))
            return reject(QStringLiteral("Fuel percentage must be between 0 and 100."));

        if (event.type == EventType::FlightDelayed && event.value < 0)
            return reject(QStringLiteral("Delay minutes cannot be negative."));
    }
    else if (isRunwayEvent(event.type))
    {
        if (event.runwayId < 0)
            return reject(QStringLiteral("Runway events require a non-negative runway ID."));

        if (!m_validRunwayIds.isEmpty() && !m_validRunwayIds.contains(event.runwayId))
            return reject(QStringLiteral("Runway ID is not in the configured valid runway list."));
    }
    else if (!isWeatherEvent(event.type))
    {
        return reject(QStringLiteral("Unknown event type."));
    }

    return true;
}

bool EventManager::processEvent(const Event& input)
{
    Event event = input;
    if (!event.occurredAt.isValid())
        event.occurredAt = QDateTime::currentDateTime();
    event.flightId = event.flightId.trimmed();
    event.details = event.details.trimmed();

    QString reason;
    if (!validateEvent(event, &reason))
    {
        emit eventRejected(reason);
        return false;
    }

    m_history.append(event);
    const QString message = eventToLogMessage(event);
    m_logMessages.append(message);

    emit eventLogged(message);
    emit eventProcessed(event);

    if (isAircraftEvent(event.type))
        emit aircraftStateChanged(event.flightId, event.type, event.value);
    else if (isRunwayEvent(event.type))
        emit runwayStateChanged(event.runwayId, event.type);
    else
        emit weatherChanged(event.type);

    return true;
}

bool EventManager::declareEmergency(const QString& flightId, qint64 simulationTime)
{
    return processEvent(makeEvent(EventType::EmergencyDeclared, simulationTime, flightId));
}

bool EventManager::changeFuel(const QString& flightId, int fuelPercent, qint64 simulationTime)
{
    return processEvent(makeEvent(EventType::FuelChanged, simulationTime, flightId,
                                  -1, fuelPercent));
}

bool EventManager::reportTechnicalIssue(const QString& flightId, const QString& details,
                                        qint64 simulationTime)
{
    return processEvent(makeEvent(EventType::TechnicalIssue, simulationTime, flightId,
                                  -1, 0, details));
}

bool EventManager::delayFlight(const QString& flightId, int delayMinutes, qint64 simulationTime)
{
    return processEvent(makeEvent(EventType::FlightDelayed, simulationTime, flightId,
                                  -1, delayMinutes));
}

bool EventManager::cancelFlight(const QString& flightId, const QString& reason,
                                qint64 simulationTime)
{
    return processEvent(makeEvent(EventType::FlightCancelled, simulationTime, flightId,
                                  -1, 0, reason));
}

bool EventManager::closeRunway(int runwayId, qint64 simulationTime)
{
    return processEvent(makeEvent(EventType::RunwayClosed, simulationTime, {}, runwayId));
}

bool EventManager::openRunway(int runwayId, qint64 simulationTime)
{
    return processEvent(makeEvent(EventType::RunwayOpened, simulationTime, {}, runwayId));
}

bool EventManager::startRunwayMaintenance(int runwayId, qint64 simulationTime)
{
    return processEvent(makeEvent(EventType::MaintenanceStarted, simulationTime, {}, runwayId));
}

bool EventManager::finishRunwayMaintenance(int runwayId, qint64 simulationTime)
{
    return processEvent(makeEvent(EventType::MaintenanceFinished, simulationTime, {}, runwayId));
}

bool EventManager::setWeather(EventType weatherType, qint64 simulationTime,
                              const QString& details)
{
    if (!isWeatherEvent(weatherType))
    {
        emit eventRejected(QStringLiteral("setWeather requires a weather EventType."));
        return false;
    }

    return processEvent(makeEvent(weatherType, simulationTime, {}, -1, 0, details));
}

QVector<Event> EventManager::eventHistory() const
{
    return m_history;
}

bool EventManager::hasLatestEvent() const
{
    return !m_history.isEmpty();
}

Event EventManager::latestEvent() const
{
    return m_history.isEmpty() ? Event{} : m_history.constLast();
}

QStringList EventManager::logMessages() const
{
    return m_logMessages;
}

void EventManager::clearHistory()
{
    m_history.clear();
    m_logMessages.clear();
}

void EventManager::setAutomaticMode(bool enabled)
{
    if (m_automaticMode == enabled)
        return;

    m_automaticMode = enabled;
    if (enabled)
        m_automaticTimer.start(m_automaticIntervalMs);
    else
        m_automaticTimer.stop();

    emit automaticModeChanged(enabled);
}

bool EventManager::automaticModeEnabled() const
{
    return m_automaticMode;
}

void EventManager::setAutomaticInterval(int milliseconds)
{
    if (milliseconds < 1000)
        milliseconds = 1000;

    m_automaticIntervalMs = milliseconds;
    m_automaticTimer.setInterval(milliseconds);

    if (m_automaticMode)
        m_automaticTimer.start();
}

int EventManager::automaticInterval() const
{
    return m_automaticIntervalMs;
}

void EventManager::setActiveFlightIds(const QStringList& flightIds)
{
    QStringList cleaned;
    for (const QString& id : flightIds)
    {
        const QString trimmed = id.trimmed();
        if (!trimmed.isEmpty() && !cleaned.contains(trimmed))
            cleaned.append(trimmed);
    }
    m_activeFlightIds = cleaned;
}

QStringList EventManager::activeFlightIds() const
{
    return m_activeFlightIds;
}

void EventManager::setValidRunwayIds(const QList<int>& runwayIds)
{
    QList<int> cleaned;
    for (int id : runwayIds)
    {
        if (id >= 0 && !cleaned.contains(id))
            cleaned.append(id);
    }
    m_validRunwayIds = cleaned;
}

QList<int> EventManager::validRunwayIds() const
{
    return m_validRunwayIds;
}

void EventManager::generateAutomaticEvent()
{
    // No configured valid entities means no random event is generated.
    const bool canUseAircraft = !m_activeFlightIds.isEmpty();
    const bool canUseRunway = !m_validRunwayIds.isEmpty();

    QVector<EventType> choices;
    if (canUseAircraft)
    {
        choices << EventType::FuelChanged
                << EventType::TechnicalIssue
                << EventType::FlightDelayed;
    }
    if (canUseRunway)
    {
        choices << EventType::RunwayClosed
                << EventType::RunwayOpened
                << EventType::MaintenanceStarted
                << EventType::MaintenanceFinished;
    }
    choices << EventType::WeatherClear
            << EventType::Rain
            << EventType::HeavyRain
            << EventType::LowVisibility
            << EventType::Storm;

    if (choices.isEmpty())
        return;

    const int choiceIndex = QRandomGenerator::global()->bounded(choices.size());
    const EventType type = choices.at(choiceIndex);
    const qint64 simulationTime = 0; // Caller may use explicit simulation time for manual events.

    if (isAircraftEvent(type))
    {
        const QString flightId =
            m_activeFlightIds.at(QRandomGenerator::global()->bounded(m_activeFlightIds.size()));

        switch (type)
        {
        case EventType::FuelChanged:
            processEvent(makeEvent(type, simulationTime, flightId, -1,
                                   QRandomGenerator::global()->bounded(101),
                                   QStringLiteral("Simulated demonstration event")));
            break;
        case EventType::TechnicalIssue:
            processEvent(makeEvent(type, simulationTime, flightId, -1, 0,
                                   QStringLiteral("Simulated demonstration event")));
            break;
        case EventType::FlightDelayed:
            processEvent(makeEvent(type, simulationTime, flightId, -1,
                                   QRandomGenerator::global()->bounded(1, 31),
                                   QStringLiteral("Simulated demonstration event")));
            break;
        default:
            break;
        }
        return;
    }

    if (isRunwayEvent(type))
    {
        const int runwayId =
            m_validRunwayIds.at(QRandomGenerator::global()->bounded(m_validRunwayIds.size()));
        processEvent(makeEvent(type, simulationTime, {}, runwayId, 0,
                               QStringLiteral("Simulated demonstration event")));
        return;
    }

    processEvent(makeEvent(type, simulationTime, {}, -1, 0,
                           QStringLiteral("Simulated demonstration event")));
}
