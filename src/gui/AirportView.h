#pragma once

#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QGraphicsLineItem>
#include <QGraphicsTextItem>
#include <QMap>
#include <vector>
#include <string>

#include "../core/Runway.h"

/**
 * @brief AirportView provides the top-down 2D graphical representation of the airport.
 * 
 * It manages the QGraphicsScene where runways, taxiways, gates, and terminals are drawn.
 * Member 3 (Aircraft Animation) can access the QGraphicsScene via scene() to add and animate
 * dynamic aircraft items.
 */
class AirportView : public QGraphicsView
{
    Q_OBJECT

public:
    explicit AirportView(QWidget* parent = nullptr);
    ~AirportView() override = default;

    /// Exposes the internal scene so Member 3 can add dynamic animated aircraft
    QGraphicsScene* scene() const { return m_scene; }

    /// Configures the visual layout for 1 to 8 runways
    void setRunwayCount(int count);

    /// Updates visual indicators (status color, aircraft callsign label) for a specific runway
    void updateRunwayVisual(int runwayId, RunwayStatus status, const std::string& currentAircraft);

    /// [MOCK / TEST CODE ONLY] Adds demo static aircraft items to test visual layout
    void setMockAircraftVisible(bool visible);

protected:
    /// Enables smooth zooming with the mouse wheel
    void wheelEvent(QWheelEvent* event) override;
    
    /// Redraws/recenters scene content when resized
    void resizeEvent(QResizeEvent* event) override;

private:
    void setupScene();
    void drawAirportLayout();
    void drawRunway(int index, qreal yPos, qreal width, qreal height);
    void drawTaxiways();
    void drawGates();
    void drawTerminal();

    QGraphicsScene* m_scene;
    int m_runwayCount = 2;

    struct RunwayVisualElements
    {
        QGraphicsRectItem* tarmacRect = nullptr;
        QGraphicsTextItem* labelText = nullptr;
        QGraphicsTextItem* statusText = nullptr;
        QGraphicsRectItem* statusBadge = nullptr;
    };

    QMap<int, RunwayVisualElements> m_runwayVisuals;
    QList<QGraphicsItem*> m_mockAircraftItems;
};
