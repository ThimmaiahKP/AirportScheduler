#include "AirportView.h"

#include <QWheelEvent>
#include <QResizeEvent>
#include <QPainter>
#include <QPen>
#include <QBrush>
#include <QFont>
#include <cmath>


// ============================================================
// CONSTRUCTOR
// ============================================================

AirportView::AirportView(QWidget* parent)
    : QGraphicsView(parent),
      m_scene(new QGraphicsScene(this)),
      m_runwayCount(2)
{
    setScene(m_scene);

    setRenderHint(QPainter::Antialiasing);
    setRenderHint(QPainter::TextAntialiasing);

    setDragMode(QGraphicsView::ScrollHandDrag);

    setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    setBackgroundBrush(
        QBrush(
            QColor(15, 20, 25)
        )
    );

    setupScene();
}


// ============================================================
// RUNWAY COUNT
// ============================================================

void AirportView::setRunwayCount(int count)
{
    if (count < 1)
    {
        count = 1;
    }

    if (count > 8)
    {
        count = 8;
    }

    /*
        IMPORTANT:

        MainWindow refreshes runway information regularly.

        updateRunwayList() calls setRunwayCount() during
        those refreshes.

        The old version rebuilt the entire QGraphicsScene
        every time, which deleted active AircraftItem
        objects while they were still moving.

        Now the scene is rebuilt ONLY if the actual runway
        count changes.
    */
    if (count == m_runwayCount)
    {
        return;
    }

    m_runwayCount = count;

    setupScene();
}


// ============================================================
// SCENE SETUP
// ============================================================

void AirportView::setupScene()
{
    /*
        This deletes everything currently inside the scene.

        Because setRunwayCount() now checks whether the runway
        count really changed, this is no longer called during
        normal dashboard refreshes.
    */
    m_scene->clear();

    m_runwayVisuals.clear();

    m_mockAircraftItems.clear();

    /*
        Coordinate space:
        1200 x 800 centered around (0, 0)
    */
    m_scene->setSceneRect(
        -600,
        -400,
        1200,
        800
    );

    drawAirportLayout();
}


// ============================================================
// AIRPORT LAYOUT
// ============================================================

void AirportView::drawAirportLayout()
{
    // --------------------------------------------------------
    // AIRPORT GROUND
    // --------------------------------------------------------

    QGraphicsRectItem* ground =
        m_scene->addRect(
            -580,
            -380,
            1160,
            760,
            QPen(
                QColor(35, 45, 60),
                2
            ),
            QBrush(
                QColor(20, 26, 34)
            )
        );

    ground->setZValue(-100);


    // --------------------------------------------------------
    // TERMINAL / GATES
    // --------------------------------------------------------

    drawTerminal();

    drawGates();


    // --------------------------------------------------------
    // TAXIWAYS
    // --------------------------------------------------------

    drawTaxiways();


    // --------------------------------------------------------
    // RUNWAYS
    // --------------------------------------------------------

    qreal startY = -150.0;

    qreal spacing =
        380.0 /
        (
            m_runwayCount > 1
                ? (m_runwayCount - 1)
                : 1
        );


    if (m_runwayCount == 1)
    {
        startY = 0.0;
    }


    for (
        int i = 0;
        i < m_runwayCount;
        ++i
    )
    {
        qreal y =
            (
                m_runwayCount == 1
            )
                ? 0.0
                : (
                    startY +
                    i * spacing
                );


        drawRunway(
            i + 1,
            y,
            750,
            48
        );
    }
}


// ============================================================
// DRAW RUNWAY
// ============================================================

void AirportView::drawRunway(
    int id,
    qreal yPos,
    qreal width,
    qreal height
)
{
    const qreal xPos =
        -width / 2.0;


    // --------------------------------------------------------
    // RUNWAY TARMAC
    // --------------------------------------------------------

    QGraphicsRectItem* tarmac =
        m_scene->addRect(
            xPos,
            yPos - height / 2.0,
            width,
            height,

            QPen(
                QColor(60, 70, 85),
                2
            ),

            QBrush(
                QColor(28, 33, 41)
            )
        );


    tarmac->setZValue(-50);


    // --------------------------------------------------------
    // CENTER LINE
    // --------------------------------------------------------

    QPen centerPen(
        QColor(
            240,
            240,
            240,
            200
        ),
        2,
        Qt::DashLine
    );


    m_scene->addLine(
        xPos + 30,
        yPos,

        xPos + width - 30,
        yPos,

        centerPen
    )->setZValue(-45);


    // --------------------------------------------------------
    // THRESHOLD MARKINGS
    // --------------------------------------------------------

    QPen thresholdPen(
        QColor(
            230,
            230,
            230,
            220
        ),
        2
    );


    for (
        int k = -16;
        k <= 16;
        k += 8
    )
    {
        m_scene->addLine(
            xPos + 10,
            yPos + k,

            xPos + 25,
            yPos + k,

            thresholdPen
        )->setZValue(-45);


        m_scene->addLine(
            xPos + width - 25,
            yPos + k,

            xPos + width - 10,
            yPos + k,

            thresholdPen
        )->setZValue(-45);
    }


    // --------------------------------------------------------
    // RUNWAY NAME
    // --------------------------------------------------------

    QString name =
        QString("RWY %1")
            .arg(
                id,
                2,
                10,
                QChar('0')
            );


    QGraphicsTextItem* label =
        m_scene->addText(
            name,
            QFont(
                "Segoe UI",
                9,
                QFont::Bold
            )
        );


    label->setDefaultTextColor(
        QColor(
            200,
            210,
            225
        )
    );


    label->setPos(
        xPos - 75,
        yPos - 12
    );


    label->setZValue(-40);


    // --------------------------------------------------------
    // STATUS BADGE
    // --------------------------------------------------------

    QGraphicsRectItem* statusBadge =
        m_scene->addRect(
            xPos + width + 10,
            yPos - 12,

            110,
            24,

            QPen(
                Qt::NoPen
            ),

            QBrush(
                QColor(
                    34,
                    197,
                    94,
                    40
                )
            )
        );


    statusBadge->setZValue(-40);


    // --------------------------------------------------------
    // STATUS TEXT
    // --------------------------------------------------------

    QGraphicsTextItem* statusText =
        m_scene->addText(
            "AVAILABLE",

            QFont(
                "Segoe UI",
                8,
                QFont::Bold
            )
        );


    statusText->setDefaultTextColor(
        QColor(
            74,
            222,
            128
        )
    );


    statusText->setPos(
        xPos + width + 14,
        yPos - 12
    );


    statusText->setZValue(-39);


    // --------------------------------------------------------
    // STORE RUNWAY VISUALS
    // --------------------------------------------------------

    RunwayVisualElements elements;

    elements.tarmacRect =
        tarmac;

    elements.labelText =
        label;

    elements.statusBadge =
        statusBadge;

    elements.statusText =
        statusText;


    m_runwayVisuals.insert(
        id,
        elements
    );
}


// ============================================================
// TAXIWAYS
// ============================================================

void AirportView::drawTaxiways()
{
    QPen taxiPen(
        QColor(
            234,
            179,
            8,
            160
        ),
        3,
        Qt::SolidLine,
        Qt::RoundCap,
        Qt::RoundJoin
    );


    // --------------------------------------------------------
    // NORTH TAXIWAY
    // --------------------------------------------------------

    m_scene->addLine(
        -420,
        -230,
        420,
        -230,
        taxiPen
    )->setZValue(-60);


    // --------------------------------------------------------
    // SOUTH TAXIWAY
    // --------------------------------------------------------

    m_scene->addLine(
        -420,
        250,
        420,
        250,
        taxiPen
    )->setZValue(-60);


    // --------------------------------------------------------
    // VERTICAL CONNECTORS
    // --------------------------------------------------------

    m_scene->addLine(
        -360,
        -230,
        -360,
        250,
        taxiPen
    )->setZValue(-60);


    m_scene->addLine(
        0,
        -230,
        0,
        250,
        taxiPen
    )->setZValue(-60);


    m_scene->addLine(
        360,
        -230,
        360,
        250,
        taxiPen
    )->setZValue(-60);


    // --------------------------------------------------------
    // TAXIWAY LABELS
    // --------------------------------------------------------

    QFont taxiFont(
        "Consolas",
        8,
        QFont::Bold
    );


    auto addTaxiLabel =
        [this, &taxiFont](
            qreal x,
            qreal y,
            const QString& text
        )
    {
        QGraphicsTextItem* item =
            m_scene->addText(
                text,
                taxiFont
            );


        item->setDefaultTextColor(
            QColor(
                234,
                179,
                8,
                200
            )
        );


        item->setPos(
            x,
            y
        );


        item->setZValue(-55);
    };


    addTaxiLabel(
        -380,
        -250,
        "TWY-A"
    );


    addTaxiLabel(
        -20,
        -250,
        "TWY-B"
    );


    addTaxiLabel(
        340,
        -250,
        "TWY-C"
    );
}


// ============================================================
// GATES
// ============================================================

void AirportView::drawGates()
{
    const qreal gateY =
        -310;


    const qreal startX =
        -320;


    const qreal gateSpacing =
        90;


    for (
        int i = 1;
        i <= 8;
        ++i
    )
    {
        const qreal x =
            startX +
            (
                i - 1
            ) * gateSpacing;


        // ----------------------------------------------------
        // GATE PARKING SLOT
        // ----------------------------------------------------

        QGraphicsRectItem* slot =
            m_scene->addRect(
                x - 28,
                gateY - 20,

                56,
                40,

                QPen(
                    QColor(
                        100,
                        116,
                        139,
                        120
                    ),
                    1,
                    Qt::DashLine
                ),

                QBrush(
                    QColor(
                        30,
                        41,
                        59,
                        80
                    )
                )
            );


        slot->setZValue(-70);


        // ----------------------------------------------------
        // GATE CONNECTOR
        // ----------------------------------------------------

        QPen connectorPen(
            QColor(
                234,
                179,
                8,
                120
            ),
            2,
            Qt::DotLine
        );


        m_scene->addLine(
            x,
            gateY + 20,

            x,
            -230,

            connectorPen
        )->setZValue(-65);


        // ----------------------------------------------------
        // GATE LABEL
        // ----------------------------------------------------

        QGraphicsTextItem* gateLabel =
            m_scene->addText(
                QString("G%1")
                    .arg(i),

                QFont(
                    "Segoe UI",
                    8,
                    QFont::Bold
                )
            );


        gateLabel->setDefaultTextColor(
            QColor(
                148,
                163,
                184
            )
        );


        gateLabel->setPos(
            x - 12,
            gateY - 18
        );


        gateLabel->setZValue(-65);
    }
}


// ============================================================
// TERMINAL
// ============================================================

void AirportView::drawTerminal()
{
    // --------------------------------------------------------
    // TERMINAL BUILDING
    // --------------------------------------------------------

    QGraphicsRectItem* terminal =
        m_scene->addRect(
            -370,
            -370,
            740,
            45,

            QPen(
                QColor(
                    71,
                    85,
                    105
                ),
                2
            ),

            QBrush(
                QColor(
                    26,
                    32,
                    44
                )
            )
        );


    terminal->setZValue(-80);


    // --------------------------------------------------------
    // TERMINAL LABEL
    // --------------------------------------------------------

    QGraphicsTextItem* terminalLabel =
        m_scene->addText(
            "MAIN TERMINAL BUILDING / APRON CONTROL",

            QFont(
                "Segoe UI",
                9,
                QFont::Bold
            )
        );


    terminalLabel->setDefaultTextColor(
        QColor(
            100,
            116,
            139
        )
    );


    terminalLabel->setPos(
        -160,
        -360
    );


    terminalLabel->setZValue(-75);


    // --------------------------------------------------------
    // CONTROL TOWER
    // --------------------------------------------------------

    QGraphicsEllipseItem* tower =
        m_scene->addEllipse(
            -520,
            -100,
            50,
            50,

            QPen(
                QColor(
                    56,
                    189,
                    248
                ),
                2
            ),

            QBrush(
                QColor(
                    15,
                    23,
                    42
                )
            )
        );


    tower->setZValue(-70);


    // --------------------------------------------------------
    // TOWER LABEL
    // --------------------------------------------------------

    QGraphicsTextItem* towerLabel =
        m_scene->addText(
            "TOWER",

            QFont(
                "Segoe UI",
                7,
                QFont::Bold
            )
        );


    towerLabel->setDefaultTextColor(
        QColor(
            56,
            189,
            248
        )
    );


    towerLabel->setPos(
        -512,
        -88
    );


    towerLabel->setZValue(-65);
}


// ============================================================
// UPDATE RUNWAY VISUAL
// ============================================================

void AirportView::updateRunwayVisual(
    int runwayId,
    RunwayStatus status,
    const std::string& currentAircraft
)
{
    if (
        !m_runwayVisuals.contains(
            runwayId
        )
    )
    {
        return;
    }


    auto& element =
        m_runwayVisuals[
            runwayId
        ];


    if (
        !element.statusBadge ||
        !element.statusText ||
        !element.tarmacRect
    )
    {
        return;
    }


    QString statusString;

    QColor badgeColor;

    QColor textColor;

    QColor tarmacBorder;


    switch (status)
    {
        // ----------------------------------------------------
        // AVAILABLE
        // ----------------------------------------------------

        case RunwayStatus::Available:
        {
            statusString =
                "AVAILABLE";


            badgeColor =
                QColor(
                    34,
                    197,
                    94,
                    50
                );


            textColor =
                QColor(
                    74,
                    222,
                    128
                );


            tarmacBorder =
                QColor(
                    60,
                    70,
                    85
                );


            break;
        }


        // ----------------------------------------------------
        // OCCUPIED
        // ----------------------------------------------------

        case RunwayStatus::Occupied:
        {
            statusString =
                currentAircraft.empty()
                    ? "OCCUPIED"
                    : QString::fromStdString(
                        currentAircraft
                    );


            badgeColor =
                QColor(
                    239,
                    68,
                    68,
                    60
                );


            textColor =
                QColor(
                    248,
                    113,
                    113
                );


            tarmacBorder =
                QColor(
                    239,
                    68,
                    68,
                    180
                );


            break;
        }


        // ----------------------------------------------------
        // CLOSED
        // ----------------------------------------------------

        case RunwayStatus::Closed:
        {
            statusString =
                "CLOSED";


            badgeColor =
                QColor(
                    100,
                    116,
                    139,
                    60
                );


            textColor =
                QColor(
                    148,
                    163,
                    184
                );


            tarmacBorder =
                QColor(
                    100,
                    116,
                    139,
                    120
                );


            break;
        }


        // ----------------------------------------------------
        // MAINTENANCE
        // ----------------------------------------------------

        case RunwayStatus::Maintenance:
        {
            statusString =
                "MAINTENANCE";


            badgeColor =
                QColor(
                    245,
                    158,
                    11,
                    60
                );


            textColor =
                QColor(
                    251,
                    191,
                    36
                );


            tarmacBorder =
                QColor(
                    245,
                    158,
                    11,
                    160
                );


            break;
        }


        // ----------------------------------------------------
        // WEATHER RESTRICTED
        // ----------------------------------------------------

        case RunwayStatus::WeatherRestricted:
        {
            statusString =
                "WEATHER RESTRICTED";


            badgeColor =
                QColor(
                    168,
                    85,
                    247,
                    60
                );


            textColor =
                QColor(
                    192,
                    132,
                    252
                );


            tarmacBorder =
                QColor(
                    168,
                    85,
                    247,
                    160
                );


            break;
        }
    }


    element.statusBadge
        ->setBrush(
            QBrush(
                badgeColor
            )
        );


    element.statusText
        ->setPlainText(
            statusString
        );


    element.statusText
        ->setDefaultTextColor(
            textColor
        );


    element.tarmacRect
        ->setPen(
            QPen(
                tarmacBorder,
                2
            )
        );
}


// ============================================================
// MOCK AIRCRAFT
//
// Kept only because AirportView.h still declares this method.
// Nothing in the finished simulation calls it.
// ============================================================

void AirportView::setMockAircraftVisible(
    bool visible
)
{
    for (
        QGraphicsItem* item :
        m_mockAircraftItems
    )
    {
        m_scene->removeItem(
            item
        );

        delete item;
    }


    m_mockAircraftItems.clear();


    if (!visible)
    {
        return;
    }


    auto addMockPlane =
        [this](
            qreal x,
            qreal y,
            const QString& callsign,
            const QColor& color
        )
    {
        QPolygonF triangle;


        triangle
            << QPointF(
                x + 14,
                y
            )
            << QPointF(
                x - 10,
                y - 8
            )
            << QPointF(
                x - 10,
                y + 8
            );


        QGraphicsPolygonItem* plane =
            m_scene->addPolygon(
                triangle,

                QPen(
                    color.lighter(),
                    1
                ),

                QBrush(
                    color
                )
            );


        plane->setZValue(10);


        m_mockAircraftItems.append(
            plane
        );


        QGraphicsTextItem* label =
            m_scene->addText(
                callsign,

                QFont(
                    "Segoe UI",
                    7,
                    QFont::Bold
                )
            );


        label->setDefaultTextColor(
            Qt::white
        );


        label->setPos(
            x - 12,
            y - 22
        );


        label->setZValue(11);


        m_mockAircraftItems.append(
            label
        );
    };


    addMockPlane(
        -200,
        -230,
        "AI203 [MOCK]",
        QColor(
            56,
            189,
            248
        )
    );


    addMockPlane(
        100,
        0,
        "EK501 [MOCK]",
        QColor(
            74,
            222,
            128
        )
    );


    addMockPlane(
        -230,
        -310,
        "BA117 [MOCK]",
        QColor(
            251,
            191,
            36
        )
    );
}


// ============================================================
// MOUSE-WHEEL ZOOM
// ============================================================

void AirportView::wheelEvent(
    QWheelEvent* event
)
{
    const qreal factor =
        (
            event
                ->angleDelta()
                .y() > 0
        )
            ? 1.15
            : 0.87;


    scale(
        factor,
        factor
    );


    event->accept();
}


// ============================================================
// RESIZE
// ============================================================

void AirportView::resizeEvent(
    QResizeEvent* event
)
{
    QGraphicsView::resizeEvent(
        event
    );


    if (m_scene)
    {
        fitInView(
            m_scene->sceneRect(),
            Qt::KeepAspectRatio
        );
    }
}