#include "AircraftItem.h"

#include <QBrush>
#include <QFont>
#include <QGraphicsScene>
#include <QPainter>
#include <QPen>
#include <QPolygonF>
#include <QStyleOptionGraphicsItem>

#include <algorithm>
#include <cmath>


// ============================================================
// CONSTRUCTOR
// ============================================================

AircraftItem::AircraftItem(
    const Aircraft& aircraft,
    QGraphicsItem* parent
)
    : QGraphicsObject(parent),
      m_flightId(
          QString::fromStdString(
              aircraft.flightId
          )
      ),
      m_emergency(
          aircraft.emergency
      )
{
    /*
        Aircraft is controlled by the simulation,
        not manually dragged by the user.
    */
    setFlag(
        QGraphicsItem::ItemIsMovable,
        false
    );

    setFlag(
        QGraphicsItem::ItemIsSelectable,
        false
    );


    /*
        IMPORTANT:

        Keep the aircraft visually large even when the
        whole airport view is scaled using fitInView().
    */
    setFlag(
        QGraphicsItem::ItemIgnoresTransformations,
        true
    );


    /*
        Put aircraft well above runways, taxiways,
        labels and other background graphics.
    */
    setZValue(1000.0);


    /*
        Approximately 60 animation updates per second.
    */
    m_timer.setInterval(16);

    m_timer.setTimerType(
        Qt::PreciseTimer
    );


    connect(
        &m_timer,
        &QTimer::timeout,
        this,
        &AircraftItem::updateMovement
    );
}


// ============================================================
// PATH
// ============================================================

void AircraftItem::setPath(
    const QVector<QPointF>& path
)
{
    pause();

    m_path = path;

    m_currentPathIndex = 0;

    m_finished = false;


    if (!m_path.isEmpty())
    {
        setPos(
            m_path.first()
        );
    }


    if (m_path.size() >= 2)
    {
        updateHeading(
            m_path[1] -
            m_path[0]
        );
    }


    /*
        Force immediate redraw.
    */
    update();
}


void AircraftItem::clearPath()
{
    pause();

    m_path.clear();

    m_currentPathIndex = 0;

    m_finished = false;
}


// ============================================================
// START / PAUSE / RESUME
// ============================================================

void AircraftItem::start()
{
    if (m_path.size() < 2)
    {
        return;
    }


    /*
        Always begin exactly from the first path point
        when this is a fresh animation.
    */
    if (
        m_currentPathIndex == 0 &&
        !m_moving
    )
    {
        setPos(
            m_path.first()
        );
    }


    m_finished = false;

    m_moving = true;


    /*
        Used to calculate actual frame delta time.
    */
    m_elapsedTimer.restart();

    m_timer.start();

    update();
}


void AircraftItem::pause()
{
    m_timer.stop();

    m_moving = false;
}


void AircraftItem::resume()
{
    if (
        m_finished ||
        m_path.size() < 2
    )
    {
        return;
    }


    m_moving = true;

    m_elapsedTimer.restart();

    m_timer.start();
}


// ============================================================
// SPEED
// ============================================================

void AircraftItem::setSpeed(
    double pixelsPerSecond
)
{
    m_speed =
        std::max(
            1.0,
            pixelsPerSecond
        );
}


double AircraftItem::speed() const
{
    return m_speed;
}


// ============================================================
// EMERGENCY
// ============================================================

void AircraftItem::setEmergency(
    bool emergency
)
{
    if (
        m_emergency ==
        emergency
    )
    {
        return;
    }


    m_emergency =
        emergency;

    update();
}


bool AircraftItem::isEmergency() const
{
    return m_emergency;
}


// ============================================================
// BASIC INFORMATION
// ============================================================

QString AircraftItem::flightId() const
{
    return m_flightId;
}


bool AircraftItem::isMoving() const
{
    return m_moving;
}


bool AircraftItem::hasFinished() const
{
    return m_finished;
}


int AircraftItem::currentPathIndex() const
{
    return m_currentPathIndex;
}


QVector<QPointF> AircraftItem::path() const
{
    return m_path;
}


// ============================================================
// BOUNDING RECTANGLE
// ============================================================

QRectF AircraftItem::boundingRect() const
{
    /*
        Big enough for:

        - aircraft
        - emergency ring
        - callsign background
        - callsign text
    */
    return QRectF(
        -42.0,
        -32.0,
        84.0,
        66.0
    );
}


// ============================================================
// DRAW AIRCRAFT
// ============================================================

void AircraftItem::paint(
    QPainter* painter,
    const QStyleOptionGraphicsItem*,
    QWidget*
)
{
    painter->setRenderHint(
        QPainter::Antialiasing,
        true
    );


    // ========================================================
    // SHADOW
    // ========================================================

    painter->setPen(
        Qt::NoPen
    );

    painter->setBrush(
        QColor(
            0,
            0,
            0,
            100
        )
    );

    painter->drawEllipse(
        QPointF(
            2,
            4
        ),
        22,
        9
    );


    // ========================================================
    // AIRCRAFT BODY
    // ========================================================

    QPolygonF body;

    body
        << QPointF(24, 0)
        << QPointF(5, -5)
        << QPointF(-7, -6)
        << QPointF(-18, -14)
        << QPointF(-22, -12)
        << QPointF(-14, -3)
        << QPointF(-24, 0)
        << QPointF(-14, 3)
        << QPointF(-18, 14)
        << QPointF(-14, 15)
        << QPointF(-7, 6)
        << QPointF(5, 5)
        << QPointF(24, 0);


    QColor bodyColor =
        m_emergency
            ? QColor(255, 90, 90)
            : QColor(56, 189, 248);


    QColor outlineColor =
        m_emergency
            ? QColor(255, 220, 220)
            : QColor(224, 242, 254);


    painter->setPen(
        QPen(
            outlineColor,
            2.0
        )
    );


    painter->setBrush(
        QBrush(
            bodyColor
        )
    );


    painter->drawPolygon(
        body
    );


    // ========================================================
    // COCKPIT
    // ========================================================

    painter->setPen(
        Qt::NoPen
    );

    painter->setBrush(
        QColor(
            10,
            25,
            40
        )
    );


    painter->drawEllipse(
        QPointF(
            14,
            0
        ),
        4,
        2.5
    );


    // ========================================================
    // EMERGENCY RING
    // ========================================================

    if (m_emergency)
    {
        painter->setBrush(
            Qt::NoBrush
        );


        painter->setPen(
            QPen(
                QColor(
                    255,
                    60,
                    60
                ),
                2.5
            )
        );


        painter->drawEllipse(
            QPointF(
                0,
                0
            ),
            29,
            22
        );
    }


    // ========================================================
    // CALLSIGN BACKGROUND
    // ========================================================

    const QRectF labelRect(
        -36,
        19,
        72,
        18
    );


    painter->setPen(
        QPen(
            QColor(
                80,
                160,
                220
            ),
            1.0
        )
    );


    painter->setBrush(
        QColor(
            5,
            15,
            28,
            225
        )
    );


    painter->drawRoundedRect(
        labelRect,
        4,
        4
    );


    // ========================================================
    // CALLSIGN TEXT
    // ========================================================

    painter->setPen(
        Qt::white
    );


    QFont font(
        "Segoe UI",
        8
    );

    font.setBold(
        true
    );


    painter->setFont(
        font
    );


    painter->drawText(
        labelRect,
        Qt::AlignCenter,
        m_flightId
    );
}


// ============================================================
// TIMER UPDATE
// ============================================================

void AircraftItem::updateMovement()
{
    if (
        !m_moving ||
        m_finished ||
        m_path.size() < 2
    )
    {
        return;
    }


    /*
        Calculate actual time since previous update.

        This gives much smoother and more reliable
        movement if Windows/Qt delays one timer callback.
    */
    double deltaSeconds = 0.016;


    if (m_elapsedTimer.isValid())
    {
        const qint64 elapsedMs =
            m_elapsedTimer.restart();


        if (elapsedMs > 0)
        {
            deltaSeconds =
                static_cast<double>(
                    elapsedMs
                )
                /
                1000.0;
        }
    }
    else
    {
        m_elapsedTimer.start();
    }


    /*
        Avoid huge jumps if the application was frozen
        or the debugger paused it.
    */
    deltaSeconds =
        std::clamp(
            deltaSeconds,
            0.001,
            0.05
        );


    const double distance =
        m_speed *
        deltaSeconds;


    moveTowardNextPoint(
        distance
    );


    /*
        Explicitly redraw after position update.
    */
    update();


    if (scene())
    {
        scene()->update();
    }
}


// ============================================================
// MOVEMENT
// ============================================================

void AircraftItem::moveTowardNextPoint(
    double distance
)
{
    if (
        m_currentPathIndex >=
        m_path.size() - 1
    )
    {
        finishMovement();

        return;
    }


    const QPointF currentPosition =
        pos();


    const QPointF targetPosition =
        m_path[
            m_currentPathIndex + 1
        ];


    const double dx =
        targetPosition.x() -
        currentPosition.x();


    const double dy =
        targetPosition.y() -
        currentPosition.y();


    const double remainingDistance =
        std::hypot(
            dx,
            dy
        );


    // ========================================================
    // ALREADY AT TARGET
    // ========================================================

    if (
        remainingDistance <= 0.01
    )
    {
        setPos(
            targetPosition
        );


        ++m_currentPathIndex;


        emit reachedPathPoint(
            m_flightId,
            m_currentPathIndex
        );


        if (
            m_currentPathIndex >=
            m_path.size() - 1
        )
        {
            finishMovement();
        }


        return;
    }


    // ========================================================
    // FACE DIRECTION OF TRAVEL
    // ========================================================

    updateHeading(
        QPointF(
            dx,
            dy
        )
    );


    // ========================================================
    // REACH TARGET THIS FRAME
    // ========================================================

    if (
        distance >=
        remainingDistance
    )
    {
        setPos(
            targetPosition
        );


        ++m_currentPathIndex;


        emit reachedPathPoint(
            m_flightId,
            m_currentPathIndex
        );


        const double leftover =
            distance -
            remainingDistance;


        if (
            m_currentPathIndex >=
            m_path.size() - 1
        )
        {
            finishMovement();

            return;
        }


        if (leftover > 0.0)
        {
            moveTowardNextPoint(
                leftover
            );
        }


        return;
    }


    // ========================================================
    // MOVE PARTWAY TO TARGET
    // ========================================================

    const double ratio =
        distance /
        remainingDistance;


    const QPointF newPosition(
        currentPosition.x() +
            dx * ratio,

        currentPosition.y() +
            dy * ratio
    );


    setPos(
        newPosition
    );
}


// ============================================================
// FINISH MOVEMENT
// ============================================================

void AircraftItem::finishMovement()
{
    if (m_finished)
    {
        return;
    }


    if (!m_path.isEmpty())
    {
        setPos(
            m_path.last()
        );
    }


    m_timer.stop();


    m_moving =
        false;


    m_finished =
        true;


    update();


    emit movementFinished(
        m_flightId
    );
}


// ============================================================
// AIRCRAFT ROTATION
// ============================================================

void AircraftItem::updateHeading(
    const QPointF& direction
)
{
    if (
        std::abs(
            direction.x()
        ) < 0.0001
        &&
        std::abs(
            direction.y()
        ) < 0.0001
    )
    {
        return;
    }


    const double angleRadians =
        std::atan2(
            direction.y(),
            direction.x()
        );


    constexpr double PI =
        3.14159265358979323846;


    const double angleDegrees =
        angleRadians *
        180.0 /
        PI;


    setRotation(
        angleDegrees
    );
}