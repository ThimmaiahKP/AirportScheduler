#pragma once

#include "../core/Aircraft.h"

#include <QElapsedTimer>
#include <QGraphicsObject>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <QTimer>
#include <QVector>

class QPainter;
class QStyleOptionGraphicsItem;
class QWidget;

class AircraftItem : public QGraphicsObject
{
    Q_OBJECT

public:
    explicit AircraftItem(
        const Aircraft& aircraft,
        QGraphicsItem* parent = nullptr
    );

    void setPath(
        const QVector<QPointF>& path
    );

    void clearPath();

    void start();
    void pause();
    void resume();

    void setSpeed(
        double pixelsPerSecond
    );

    double speed() const;

    void setEmergency(
        bool emergency
    );

    bool isEmergency() const;

    QString flightId() const;

    bool isMoving() const;

    bool hasFinished() const;

    int currentPathIndex() const;

    QVector<QPointF> path() const;

signals:

    void reachedPathPoint(
        const QString& flightId,
        int pathIndex
    );

    void movementFinished(
        const QString& flightId
    );

protected:

    QRectF boundingRect() const override;

    void paint(
        QPainter* painter,
        const QStyleOptionGraphicsItem* option,
        QWidget* widget = nullptr
    ) override;

private slots:

    void updateMovement();

private:

    void moveTowardNextPoint(
        double distance
    );

    void finishMovement();

    void updateHeading(
        const QPointF& direction
    );

private:

    QString m_flightId;

    bool m_emergency = false;

    QVector<QPointF> m_path;

    int m_currentPathIndex = 0;

    /*
        Scene pixels per second.

        Slightly faster than the original so movement
        is immediately noticeable.
    */
    double m_speed = 140.0;

    QTimer m_timer;

    /*
        Real elapsed time is used instead of assuming
        every timer callback occurs exactly on time.
    */
    QElapsedTimer m_elapsedTimer;

    bool m_moving = false;

    bool m_finished = false;
};