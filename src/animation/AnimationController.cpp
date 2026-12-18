#include "AnimationController.h"

#include "../core/Aircraft.h"

#include <QStringList>


// ============================================================
// CONSTRUCTOR
// ============================================================

AnimationController::AnimationController(
    QGraphicsScene* scene,
    QObject* parent
)
    : QObject(parent),
      m_scene(scene)
{
}


// ============================================================
// DESTRUCTOR
// ============================================================

AnimationController::~AnimationController()
{
    /*
        Clean up any aircraft still owned by the controller.

        At application shutdown it is safe to delete them
        directly because the animation loop is ending.
    */
    const auto values =
        m_aircraft.values();


    for (
        const ManagedAircraft& managed :
        values
    )
    {
        if (!managed.item)
        {
            continue;
        }


        managed.item->pause();


        if (
            m_scene &&
            managed.item->scene() == m_scene
        )
        {
            m_scene->removeItem(
                managed.item
            );
        }


        delete managed.item;
    }


    m_aircraft.clear();
}


// ============================================================
// ADD AIRCRAFT
// ============================================================

bool AnimationController::addAircraft(
    const Aircraft& aircraftData
)
{
    if (
        !m_scene ||
        aircraftData.flightId.empty()
    )
    {
        return false;
    }


    const QString id =
        QString::fromStdString(
            aircraftData.flightId
        );


    if (
        m_aircraft.contains(id)
    )
    {
        return false;
    }


    auto* item =
        new AircraftItem(
            aircraftData
        );


    item->setSpeed(
        m_baseSpeed *
        m_speedMultiplier
    );


    /*
        Aircraft is now part of the airport graphics scene.
    */
    m_scene->addItem(
        item
    );


    // --------------------------------------------------------
    // PATH WAYPOINT SIGNAL
    // --------------------------------------------------------

    connect(
        item,
        &AircraftItem::reachedPathPoint,
        this,
        &AnimationController::handlePathPointReached
    );


    // --------------------------------------------------------
    // FINISHED SIGNAL
    // --------------------------------------------------------

    connect(
        item,
        &AircraftItem::movementFinished,
        this,
        &AnimationController::handleMovementFinished
    );


    /*
        Extra safety:

        If Qt deletes an aircraft graphics object for some
        external reason, remove the stale pointer from our map.

        This prevents AnimationController from later trying to
        access an object that no longer exists.
    */
    connect(
        item,
        &QObject::destroyed,
        this,

        [this, id]()
        {
            auto it =
                m_aircraft.find(
                    id
                );


            if (
                it != m_aircraft.end()
            )
            {
                /*
                    Only remove the map entry.

                    The QObject is already being destroyed.
                */
                m_aircraft.erase(
                    it
                );
            }
        }
    );


    m_aircraft.insert(
        id,
        ManagedAircraft{
            item,
            -1
        }
    );


    return true;
}


// ============================================================
// REMOVE AIRCRAFT
// ============================================================

bool AnimationController::removeAircraft(
    const QString& flightId
)
{
    auto it =
        m_aircraft.find(
            flightId
        );


    if (
        it ==
        m_aircraft.end()
    )
    {
        return false;
    }


    AircraftItem* item =
        it->item;


    /*
        Remove from controller bookkeeping FIRST.

        This prevents any further callbacks from treating this
        aircraft as active.
    */
    m_aircraft.erase(
        it
    );


    if (!item)
    {
        return true;
    }


    /*
        Stop its own movement timer before removing it.
    */
    item->pause();


    /*
        Remove immediately from the visible airport.
    */
    if (
        m_scene &&
        item->scene() == m_scene
    )
    {
        m_scene->removeItem(
            item
        );
    }


    /*
        CRITICAL FIX:

        Do NOT use:

            delete item;

        here.

        removeAircraft() can be called while AircraftItem is
        still executing movementFinished() from its QTimer
        callback.

        deleteLater() waits until control returns to Qt's event
        loop before destroying the QObject safely.
    */
    item->deleteLater();


    return true;
}


// ============================================================
// FIND AIRCRAFT
// ============================================================

AircraftItem* AnimationController::aircraft(
    const QString& flightId
) const
{
    const auto it =
        m_aircraft.constFind(
            flightId
        );


    if (
        it ==
        m_aircraft.constEnd()
    )
    {
        return nullptr;
    }


    return it->item;
}


// ============================================================
// ACTIVE IDS
// ============================================================

QStringList
AnimationController::activeAircraftIds() const
{
    return m_aircraft.keys();
}


// ============================================================
// SET PATH
// ============================================================

bool AnimationController::setPath(
    const QString& flightId,
    const QVector<QPointF>& path
)
{
    AircraftItem* item =
        aircraft(
            flightId
        );


    if (
        !item ||
        path.size() < 2
    )
    {
        return false;
    }


    item->setPath(
        path
    );


    return true;
}


// ============================================================
// SET RUNWAY WAYPOINT
// ============================================================

bool AnimationController::setRunwayWaypoint(
    const QString& flightId,
    int pathIndex
)
{
    auto it =
        m_aircraft.find(
            flightId
        );


    if (
        it ==
        m_aircraft.end()
    )
    {
        return false;
    }


    if (pathIndex < 0)
    {
        return false;
    }


    it->runwayWaypointIndex =
        pathIndex;


    return true;
}


// ============================================================
// START AIRCRAFT
// ============================================================

bool AnimationController::startAircraft(
    const QString& flightId
)
{
    AircraftItem* item =
        aircraft(
            flightId
        );


    if (!item)
    {
        return false;
    }


    item->setSpeed(
        m_baseSpeed *
        m_speedMultiplier
    );


    item->start();


    return true;
}


// ============================================================
// PAUSE AIRCRAFT
// ============================================================

bool AnimationController::pauseAircraft(
    const QString& flightId
)
{
    AircraftItem* item =
        aircraft(
            flightId
        );


    if (!item)
    {
        return false;
    }


    item->pause();


    return true;
}


// ============================================================
// RESUME AIRCRAFT
// ============================================================

bool AnimationController::resumeAircraft(
    const QString& flightId
)
{
    AircraftItem* item =
        aircraft(
            flightId
        );


    if (!item)
    {
        return false;
    }


    item->resume();


    return true;
}


// ============================================================
// START ALL
// ============================================================

void AnimationController::startAll()
{
    for (
        auto it =
            m_aircraft.begin();

        it !=
            m_aircraft.end();

        ++it
    )
    {
        if (!it->item)
        {
            continue;
        }


        it->item->setSpeed(
            m_baseSpeed *
            m_speedMultiplier
        );


        it->item->start();
    }
}


// ============================================================
// PAUSE ALL
// ============================================================

void AnimationController::pauseAll()
{
    for (
        auto it =
            m_aircraft.begin();

        it !=
            m_aircraft.end();

        ++it
    )
    {
        if (it->item)
        {
            it->item->pause();
        }
    }
}


// ============================================================
// RESUME ALL
// ============================================================

void AnimationController::resumeAll()
{
    for (
        auto it =
            m_aircraft.begin();

        it !=
            m_aircraft.end();

        ++it
    )
    {
        if (it->item)
        {
            it->item->resume();
        }
    }
}


// ============================================================
// SPEED MULTIPLIER
// ============================================================

void AnimationController::setSpeedMultiplier(
    double multiplier
)
{
    if (multiplier <= 0.0)
    {
        return;
    }


    m_speedMultiplier =
        multiplier;


    for (
        auto it =
            m_aircraft.begin();

        it !=
            m_aircraft.end();

        ++it
    )
    {
        if (it->item)
        {
            it->item->setSpeed(
                m_baseSpeed *
                m_speedMultiplier
            );
        }
    }
}


double AnimationController::speedMultiplier() const
{
    return m_speedMultiplier;
}


// ============================================================
// BASE SPEED
// ============================================================

void AnimationController::setAircraftBaseSpeed(
    double pixelsPerSecond
)
{
    if (
        pixelsPerSecond <= 0.0
    )
    {
        return;
    }


    m_baseSpeed =
        pixelsPerSecond;


    for (
        auto it =
            m_aircraft.begin();

        it !=
            m_aircraft.end();

        ++it
    )
    {
        if (it->item)
        {
            it->item->setSpeed(
                m_baseSpeed *
                m_speedMultiplier
            );
        }
    }
}


double AnimationController::aircraftBaseSpeed() const
{
    return m_baseSpeed;
}


// ============================================================
// EMERGENCY VISUAL STATE
// ============================================================

bool AnimationController::setEmergency(
    const QString& flightId,
    bool emergency
)
{
    AircraftItem* item =
        aircraft(
            flightId
        );


    if (!item)
    {
        return false;
    }


    item->setEmergency(
        emergency
    );


    return true;
}


// ============================================================
// PATH POINT REACHED
// ============================================================

void AnimationController::handlePathPointReached(
    const QString& flightId,
    int pathIndex
)
{
    const auto it =
        m_aircraft.constFind(
            flightId
        );


    if (
        it ==
        m_aircraft.constEnd()
    )
    {
        return;
    }


    if (
        it->runwayWaypointIndex ==
        pathIndex
    )
    {
        emit aircraftReachedRunway(
            flightId
        );
    }
}


// ============================================================
// MOVEMENT FINISHED
// ============================================================

void AnimationController::handleMovementFinished(
    const QString& flightId
)
{
    /*
        IMPORTANT:

        Do not delete the AircraftItem here.

        main.cpp receives aircraftAnimationFinished(),
        completes the aircraft in SimulationController,
        and asks removeAircraft() to clean it up safely.
    */

    emit aircraftReachedDestination(
        flightId
    );


    emit aircraftAnimationFinished(
        flightId
    );
}