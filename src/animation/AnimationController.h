#pragma once

#include "AircraftItem.h"

#include <QObject>
#include <QGraphicsScene>
#include <QHash>
#include <QPointF>
#include <QString>
#include <QVector>
#include <QStringList>

struct Aircraft;

/*
 * Member 3 - Aircraft Movement / Animation
 *
 * Manages multiple AircraftItem objects inside the airport scene.
 * Scheduling and route calculation remain outside this class.
 */
class AnimationController : public QObject
{
    Q_OBJECT

public:
    explicit AnimationController(QGraphicsScene* scene,
                                 QObject* parent = nullptr);
    ~AnimationController() override;

    bool addAircraft(const Aircraft& aircraft);
    bool removeAircraft(const QString& flightId);

    AircraftItem* aircraft(const QString& flightId) const;
    QStringList activeAircraftIds() const;

    bool setPath(const QString& flightId,
                 const QVector<QPointF>& path);

    bool setRunwayWaypoint(const QString& flightId,
                           int pathIndex);

    bool startAircraft(const QString& flightId);
    bool pauseAircraft(const QString& flightId);
    bool resumeAircraft(const QString& flightId);

    void startAll();
    void pauseAll();
    void resumeAll();

    void setSpeedMultiplier(double multiplier);
    double speedMultiplier() const;

    void setAircraftBaseSpeed(double pixelsPerSecond);
    double aircraftBaseSpeed() const;

    bool setEmergency(const QString& flightId, bool emergency);

signals:
    void aircraftReachedRunway(const QString& flightId);
    void aircraftReachedDestination(const QString& flightId);
    void aircraftAnimationFinished(const QString& flightId);

private slots:
    void handlePathPointReached(const QString& flightId, int pathIndex);
    void handleMovementFinished(const QString& flightId);

private:
    struct ManagedAircraft
    {
        AircraftItem* item = nullptr;
        int runwayWaypointIndex = -1;
    };

    QGraphicsScene* m_scene = nullptr;
    QHash<QString, ManagedAircraft> m_aircraft;
    double m_speedMultiplier = 1.0;
    double m_baseSpeed = 100.0;
};
