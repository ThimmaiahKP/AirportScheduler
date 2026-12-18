#pragma once

#include "Event.h"

#include <QObject>
#include <QRandomGenerator>
#include <QStringList>
#include <QTimer>
#include <QVector>

class EventManager final : public QObject
{
    Q_OBJECT

public:
    explicit EventManager(QObject* parent = nullptr);

    // Validates, records, and announces an event. Returns false if rejected.
    bool processEvent(const Event& event);

    // Convenience APIs for GUI/controller use.
    bool declareEmergency(const QString& flightId, qint64 simulationTime = 0);
    bool changeFuel(const QString& flightId, int fuelPercent, qint64 simulationTime = 0);
    bool reportTechnicalIssue(const QString& flightId, const QString& details = {},
                              qint64 simulationTime = 0);
    bool delayFlight(const QString& flightId, int delayMinutes, qint64 simulationTime = 0);
    bool cancelFlight(const QString& flightId, const QString& reason = {},
                      qint64 simulationTime = 0);

    bool closeRunway(int runwayId, qint64 simulationTime = 0);
    bool openRunway(int runwayId, qint64 simulationTime = 0);
    bool startRunwayMaintenance(int runwayId, qint64 simulationTime = 0);
    bool finishRunwayMaintenance(int runwayId, qint64 simulationTime = 0);

    bool setWeather(EventType weatherType, qint64 simulationTime = 0,
                    const QString& details = {});

    // History is returned by value to prevent callers modifying internal history.
    QVector<Event> eventHistory() const;
    bool hasLatestEvent() const;
    Event latestEvent() const;
    QStringList logMessages() const;
    void clearHistory();

    // Automatic mode only generates demonstration/test inputs.
    void setAutomaticMode(bool enabled);
    bool automaticModeEnabled() const;
    void setAutomaticInterval(int milliseconds);
    int automaticInterval() const;

    // The application supplies real active IDs; the manager never invents flight IDs.
    void setActiveFlightIds(const QStringList& flightIds);
    QStringList activeFlightIds() const;

    // Supply valid runway IDs from the master simulation.
    void setValidRunwayIds(const QList<int>& runwayIds);
    QList<int> validRunwayIds() const;

signals:
    void eventProcessed(const Event& event);
    void eventLogged(const QString& message);
    void eventRejected(const QString& reason);

    // These report an accepted event/request. The controller owns and updates master state.
    void aircraftStateChanged(const QString& flightId, EventType eventType, int value);
    void runwayStateChanged(int runwayId, EventType eventType);
    void weatherChanged(EventType weatherType);

    void automaticModeChanged(bool enabled);

private slots:
    void generateAutomaticEvent();

private:
    bool validateEvent(const Event& event, QString* reason) const;
    static bool isAircraftEvent(EventType type);
    static bool isRunwayEvent(EventType type);
    static bool isWeatherEvent(EventType type);
    Event makeEvent(EventType type, qint64 simulationTime,
                    const QString& flightId = {}, int runwayId = -1,
                    int value = 0, const QString& details = {}) const;

    QVector<Event> m_history;
    QStringList m_logMessages;
    QStringList m_activeFlightIds;
    QList<int> m_validRunwayIds;
    QTimer m_automaticTimer;
    bool m_automaticMode = false;
    int m_automaticIntervalMs = 15000;
};
