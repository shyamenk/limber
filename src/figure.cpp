#include "figure.h"

#include <QLineF>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>
#include <QtQml>

namespace {

// Every pose is drawn on a 100 by 100 canvas, scaled to the item.
constexpr qreal canvas = 100;

QPointF polar(qreal length, qreal degrees) {
    return {length * qCos(qDegreesToRadians(degrees)), length * qSin(qDegreesToRadians(degrees))};
}

// A smooth outline through the points.
QPainterPath spline(const QList<QPointF> &points, bool closed = true) {
    const qsizetype n = points.size();
    auto at = [&](qsizetype i) { return closed ? points[(i + n) % n] : points[qBound<qsizetype>(0, i, n - 1)]; };
    QPainterPath path(points.first());
    for (qsizetype i = 0; i < (closed ? n : n - 1); ++i)
        path.cubicTo(at(i) + (at(i + 1) - at(i - 1)) / 6, at(i + 1) - (at(i + 2) - at(i)) / 6, at(i + 1));
    if (closed)
        path.closeSubpath();
    return path;
}

QPainterPath circle(const QPointF &center, qreal radius) {
    QPainterPath path;
    path.addEllipse(center, radius, radius);
    return path;
}

// A limb that narrows from one joint to the next, rounded at both.
QPainterPath limb(const QPointF &from, qreal fromRadius, const QPointF &to, qreal toRadius) {
    const QLineF line(from, to);
    const QPointF along = (to - from) / line.length();
    const QPointF across(-along.y(), along.x());
    // Where the straight sides touch both circles, so no bump shows.
    const qreal lean = (fromRadius - toRadius) / line.length();
    const QPointF left = along * lean + across * qSqrt(1 - lean * lean);
    const QPointF right = along * lean - across * qSqrt(1 - lean * lean);
    QPainterPath sides;
    sides.addPolygon(
        QPolygonF{from + left * fromRadius, to + left * toRadius, to + right * toRadius, from + right * fromRadius});
    sides.closeSubpath();
    return sides.united(circle(from, fromRadius)).united(circle(to, toRadius));
}

// A sleeve ends in a straight cuff.
QPainterPath sleeve(const QPointF &from, qreal fromRadius, const QPointF &to, qreal toRadius) {
    const QLineF line(from, to);
    const QPointF across = QPointF(-line.dy(), line.dx()) / line.length();
    QPainterPath path;
    path.addPolygon(QPolygonF{from + across * fromRadius, to + across * toRadius, to - across * toRadius,
                              from - across * fromRadius});
    path.closeSubpath();
    return path;
}

void arrow(QPainter &p, const QPainterPath &shaft, const QColor &color) {
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(color, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(shaft);
    const QPointF tip = shaft.pointAtPercent(1);
    const QPointF before = shaft.pointAtPercent(0.9);
    const qreal heading = qRadiansToDegrees(qAtan2(tip.y() - before.y(), tip.x() - before.x()));
    p.drawPolyline(QPolygonF{tip + polar(4, heading + 145), tip, tip + polar(4, heading - 145)});
    p.setPen(Qt::NoPen);
}

void ghost(QPainter &p, const QPainterPath &outline, const QColor &color) {
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(color, 0.6, Qt::DashLine, Qt::RoundCap));
    p.drawPath(outline);
    p.setPen(Qt::NoPen);
}

QPainterPath headProfile(const QPointF &center) {
    return spline({{0, -17},
                   {8, -14.5},
                   {12, -8},
                   {12.3, -3},
                   {15.2, 2.2},
                   {12.9, 4.6},
                   {13, 8},
                   {12, 12.6},
                   {8, 14.6},
                   {2, 11.5},
                   {-5, 10},
                   {-11.5, 5},
                   {-14, -3},
                   {-11, -12}})
        .translated(center);
}

// Seen from the front, the head tips over the base of the neck.
constexpr QPointF neckBase(50, 56);

QTransform headAt(qreal tilt) {
    QTransform place;
    place.translate(neckBase.x(), neckBase.y());
    place.rotate(tilt);
    return place;
}

QPainterPath headFront() {
    return spline({{0, -42},
                   {8.5, -39},
                   {12, -30},
                   {11, -20},
                   {6.5, -11.5},
                   {0, -9},
                   {-6.5, -11.5},
                   {-11, -20},
                   {-12, -30},
                   {-8.5, -39}});
}

// The hand seen from the thumb side, pointing right from the wrist.
struct Hand {
    QPainterPath outline;
    QPainterPath thumb;
};

Hand sideHand(const QPointF &wrist, qreal degrees, bool palmUp) {
    QTransform place;
    place.translate(wrist.x(), wrist.y());
    place.rotate(degrees);
    if (!palmUp)
        place.scale(1, -1);
    const QPainterPath outline = spline({{-3, -4.8},
                                         {4, -5.6},
                                         {11, -6.2},
                                         {18, -4.8},
                                         {27, -3.9},
                                         {34, -3.1},
                                         {37.5, -0.6},
                                         {35, 2.2},
                                         {27, 3.6},
                                         {18, 4.9},
                                         {9, 5.6},
                                         {-3, 4.9}});
    // Palm down, the thumb hangs clear of the palm, which tells the two apart.
    const QPointF knuckle = palmUp ? QPointF(13, -2.6) : QPointF(13, -5.5);
    const QPointF tip = palmUp ? QPointF(20, -3) : QPointF(20, -9.5);
    const QPainterPath thumb = limb({5, 0}, 3.9, knuckle, 2.9).united(limb(knuckle, 2.9, tip, 2.2));
    return {place.map(outline), place.map(thumb)};
}

} // namespace

Figure::Figure(QQuickItem *parent) : QQuickPaintedItem(parent) {
    setAntialiasing(true);
    connect(this, &Figure::changed, this, [this] { update(); });
}

void Figure::registerType() {
    qmlRegisterType<Figure>("Limber", 1, 0, "Figure");
}

QColor Figure::mix(qreal foreground) const {
    const qreal rest = 1 - foreground;
    return QColor::fromRgbF(m_foreground.redF() * foreground + m_background.redF() * rest,
                            m_foreground.greenF() * foreground + m_background.greenF() * rest,
                            m_foreground.blueF() * foreground + m_background.blueF() * rest);
}

void Figure::paint(QPainter *painter) {
    QPainter &p = *painter;
    const qreal scale = qMin(width(), height()) / canvas;
    p.setRenderHint(QPainter::Antialiasing);
    p.translate((width() - canvas * scale) / 2, (height() - canvas * scale) / 2);
    p.scale(scale, scale);
    p.setClipRect(QRectF(0, 0, canvas, canvas));
    p.setPen(Qt::NoPen);
    if (m_mirrored) {
        p.translate(canvas, 0);
        p.scale(-1, 1);
    }
    if (m_exercise == "chin-tuck")
        paintChinTuck(p);
    else if (m_exercise == "shoulder-rolls")
        paintShoulderRolls(p);
    else if (m_exercise == "side-neck")
        paintSideNeck(p);
    else if (m_exercise == "blade-squeeze")
        paintBladeSqueeze(p);
    else if (m_exercise == "wrist-palm-up")
        paintWristStretch(p, true);
    else if (m_exercise == "wrist-palm-down")
        paintWristStretch(p, false);
    else if (m_exercise == "palms-together")
        paintPalmsTogether(p);
}

void Figure::paintSideBody(QPainter &p, const QPointF &head, const QPointF &shoulder, bool neckWorks) const {
    // The chair's back.
    p.setBrush(mix(0.16));
    p.drawRoundedRect(QRectF(15, 66, 5.5, 50), 3, 3);

    // The neck runs from fixed shoulders to wherever the head is, so it
    // leans forward at the start and stands upright in the hold.
    const QPointF nape = head + QPointF(-11.5, 4), throat = head + QPointF(6, 12);
    QPainterPath neck(QPointF(32, 66));
    neck.cubicTo(QPointF(39, 58), nape + QPointF(-0.5, 10), nape);
    neck.lineTo(throat);
    neck.cubicTo(throat + QPointF(-2, 6), QPointF(59, 56), QPointF(63, 68));
    neck.closeSubpath();
    p.setBrush(mix(0.66));
    p.drawPath(neck);

    // The back of the neck does the work.
    QPainterPath band(QPointF(32, 66));
    band.cubicTo(QPointF(39, 58), nape + QPointF(-0.5, 10), nape);
    band.lineTo(nape + QPointF(7, 3));
    band.cubicTo(nape + QPointF(6, 12), QPointF(47, 59), QPointF(43, 68));
    band.closeSubpath();
    if (neckWorks) {
        p.setBrush(m_accent);
        p.drawPath(band.intersected(neck));
    }

    const QPainterPath face = headProfile(head);
    p.setBrush(mix(0.78));
    p.drawPath(face);
    p.setBrush(mix(0.62));
    p.drawEllipse(head + QPointF(-2, 0.5), 2.1, 3.3);

    const QPainterPath torso = spline({{36, 61},
                                       {46, 64.5},
                                       {58, 63.5},
                                       {66, 68},
                                       {72, 77},
                                       {72.5, 88},
                                       {70, 101},
                                       {69, 116},
                                       {32, 116},
                                       {30, 101},
                                       {25.5, 88},
                                       {24.5, 76},
                                       {28.5, 66}});
    p.setBrush(mix(0.36));
    p.drawPath(torso);
    p.setBrush(mix(0.46));
    p.drawPath(limb(shoulder, 10, {45, 118}, 7.6));
}

void Figure::paintChinTuck(QPainter &p) const {
    const QPointF startHead(63, 35), holdHead(52, 34);
    paintSideBody(p, startHead + (holdHead - startHead) * m_progress, {46, 79}, true);
    if (m_guides) {
        ghost(p, headProfile(startHead), mix(0.5));
        QPainterPath shaft(QPointF(92, 35));
        shaft.lineTo(QPointF(81, 35));
        arrow(p, shaft, m_accent);
    }
}

void Figure::paintShoulderRolls(QPainter &p) const {
    // Progress is once around: up, back, down and forward again.
    const QPointF middle(46, 79);
    const QPointF shoulder = middle + polar(5, -360 * m_progress);
    paintSideBody(p, {52, 34}, shoulder, false);
    p.setBrush(m_accent);
    p.drawPath(circle(shoulder, 7));

    if (m_guides) {
        QPainterPath shaft;
        const QRectF orbit(middle.x() - 19, middle.y() - 19, 38, 38);
        shaft.arcMoveTo(orbit, 20);
        shaft.arcTo(orbit, 20, 150);
        arrow(p, shaft, m_accent);
    }
}

void Figure::paintFrontBody(QPainter &p, qreal tilt, bool neckWorks, bool armsRest) const {
    const QTransform place = headAt(tilt);
    p.setBrush(mix(0.16));
    p.drawRoundedRect(QRectF(27, 74, 46, 50), 4, 4);

    const QPointF left = place.map(QPointF(-8, -17)), right = place.map(QPointF(8, -17));
    QPainterPath neck(QPointF(30, 70));
    neck.cubicTo(QPointF(41, 64), left + QPointF(-0.5, 10), left);
    neck.lineTo(right);
    neck.cubicTo(right + QPointF(0.5, 10), QPointF(59, 64), QPointF(70, 70));
    neck.closeSubpath();
    p.setBrush(mix(0.66));
    p.drawPath(neck);

    // The side the head leans away from is stretched.
    if (neckWorks) {
        QPainterPath band(QPointF(30, 70));
        band.cubicTo(QPointF(41, 64), left + QPointF(-0.5, 10), left);
        band.lineTo(place.map(QPointF(-2.5, -15)));
        band.cubicTo(place.map(QPointF(-2.5, -8)), QPointF(46, 64), QPointF(40, 72));
        band.closeSubpath();
        p.setBrush(m_accent);
        p.drawPath(band.intersected(neck));
    }

    p.setBrush(mix(0.62));
    for (const qreal side : {-1, 1})
        p.drawPath(place.map(circle({side * 12, -25}, 2.6)));
    p.setBrush(mix(0.78));
    p.drawPath(place.map(headFront()));

    if (armsRest) {
        p.setBrush(mix(0.46));
        p.drawPath(limb({25, 79}, 9, {21, 118}, 7));
        p.drawPath(limb({75, 79}, 9, {79, 118}, 7));
    }
    p.setBrush(mix(0.36));
    p.drawPath(spline({{50, 70},
                       {58, 68},
                       {66, 67.5},
                       {75, 70.5},
                       {77, 80},
                       {72, 94},
                       {70, 118},
                       {30, 118},
                       {28, 94},
                       {23, 80},
                       {25, 70.5},
                       {34, 67.5},
                       {42, 68}}));
}

void Figure::paintSideNeck(QPainter &p) const {
    paintFrontBody(p, 34 * m_progress, true, true);
    if (m_guides) {
        ghost(p, headAt(0).map(headFront()), mix(0.5));
        QPainterPath shaft;
        const QRectF orbit(neckBase.x() - 50, neckBase.y() - 50, 100, 100);
        shaft.arcMoveTo(orbit, 72);
        shaft.arcTo(orbit, 72, -32);
        arrow(p, shaft, m_accent);
    }
}

void Figure::paintBladeSqueeze(QPainter &p) const {
    // Seen from behind, where the shoulder blades are.
    p.setBrush(mix(0.66));
    p.drawPath(sleeve({50, 44}, 7.5, {50, 70}, 8.5));
    p.drawPath(spline({{50, 62}, {58, 64}, {70, 72}, {50, 76}, {30, 72}, {42, 64}}));
    p.setBrush(mix(0.62));
    for (const qreal side : {-1, 1})
        p.drawPath(circle({50 + side * 12, 32}, 2.6));
    p.setBrush(mix(0.78));
    p.drawPath(spline(
        {{50, 13}, {58.5, 16}, {62, 25}, {61, 35}, {56, 44}, {50, 46}, {44, 44}, {39, 35}, {38, 25}, {41.5, 16}}));

    p.setBrush(mix(0.36));
    p.drawPath(spline({{50, 67},
                       {60, 65.5},
                       {70, 66},
                       {77, 71},
                       {77, 80},
                       {72, 94},
                       {70, 118},
                       {30, 118},
                       {28, 94},
                       {23, 80},
                       {23, 71},
                       {30, 66},
                       {40, 65.5}}));

    for (const qreal side : {-1, 1}) {
        p.save();
        p.translate(50, 0);
        p.scale(side, 1);
        // Elbows start forward, so they look closer in, and open out wide.
        const QPointF shoulder(23, 73), elbow(30 + 9 * m_progress, 44 + 5 * m_progress), hand(3, 37);
        p.setPen(QPen(mix(0.78), 0.7));
        p.setBrush(mix(0.58));
        p.drawPath(limb(elbow, 5, hand, 4));
        p.setPen(Qt::NoPen);
        p.setBrush(mix(0.46));
        p.drawPath(limb(shoulder, 8, elbow, 6.2));

        const qreal blade = 13.5 - 5 * m_progress;
        p.setBrush(m_accent);
        p.drawPath(spline({{blade - 4, 78}, {blade + 6, 77}, {blade + 5, 86}, {blade - 1, 95}, {blade - 4, 88}}));
        if (m_guides) {
            QPainterPath shaft(QPointF(36, 88));
            shaft.lineTo(QPointF(27, 88));
            arrow(p, shaft, m_accent);
        }
        p.restore();
    }
}

void Figure::paintWristStretch(QPainter &p, bool palmUp) const {
    p.translate(0, -10);
    const QPointF wrist(49, 36);
    const qreal bend = 76 * m_progress;
    const Hand hand = sideHand(wrist, bend, palmUp);

    // The helping hand comes from behind and holds the fingers all the way.
    const QPointF grip = wrist + polar(26, bend);
    const QPointF helperElbow(-20, 112);
    const QPointF helperWrist = grip + QPointF(-15, 15) + QPointF(-3, -6) * m_progress;
    const QPainterPath helperArm = limb(helperElbow, 12, helperWrist, 5.4);
    p.setBrush(mix(0.5));
    p.drawPath(helperArm.united(limb(helperWrist, 5.4, grip, 7.2)));
    p.setBrush(mix(0.28));
    p.drawPath(sleeve(helperElbow, 15, helperElbow + (helperWrist - helperElbow) * 0.6, 10));

    const QPainterPath forearm = limb({-12, 37}, 11, wrist, 5);
    p.setBrush(mix(0.78));
    p.drawPath(forearm.united(hand.outline).united(circle(wrist, 5.3)));

    // The stretch is felt along the top: the inside of the forearm with the
    // palm up, and the back of it with the palm down.
    QPainterPath band = spline({{18, 20}, {34, 24}, {46, 29}, {46, 33.5}, {34, 32.5}, {18, 31.5}});
    p.setBrush(m_accent);
    p.drawPath(band.intersected(forearm));

    p.setBrush(mix(0.68));
    p.drawPath(hand.thumb);

    // Its fingers wrap over the far side of the hand, so only their ends show.
    p.save();
    p.translate(grip);
    p.rotate(bend);
    p.setPen(QPen(mix(0.78), 0.7));
    p.setBrush(mix(0.5));
    for (int finger = 0; finger < 4; ++finger)
        p.drawRoundedRect(QRectF(finger * 4.5 - 8.5, -6.8, 4.5, 8 - qAbs(finger - 1.3) * 0.7), 2.2, 2.2);
    p.restore();

    // The sleeve.
    p.setBrush(mix(0.36));
    p.drawPath(sleeve({-12, 37}, 14, {19, 36.5}, 11));

    if (m_guides) {
        ghost(p, sideHand(wrist, 0, palmUp).outline, mix(0.5));
        QPainterPath shaft;
        const QRectF orbit(wrist.x() - 43, wrist.y() - 43, 86, 86);
        shaft.arcMoveTo(orbit, -14);
        shaft.arcTo(orbit, -14, -40);
        arrow(p, shaft, m_accent);
    }
}

void Figure::paintPalmsTogether(QPainter &p) const {
    // Further away than the other front view, so the hands fit down to the lap.
    p.translate(11, -9);
    p.scale(0.78, 0.78);
    paintFrontBody(p, 0, false, false);
    p.setBrush(mix(0.28));
    for (const qreal side : {-1, 1})
        p.drawPath(limb({50 + side * 11, 122}, 13, {50 + side * 17, 146}, 14));

    // The hands sink with the palms together while the elbows open out.
    const qreal wristHeight = 98 + 17 * m_progress;
    auto palm = [](qreal height) {
        return spline({{0, -27}, {2.6, -25.5}, {4.2, -17}, {6, -8}, {6.6, 0}, {4.5, 4.5}, {0, 5}})
            .translated(50, height);
    };
    for (const qreal side : {-1, 1}) {
        p.save();
        p.translate(50, 0);
        p.scale(side, 1);
        p.translate(-50, 0);
        const QPointF shoulder(75, 79), elbow(85 + 6 * m_progress, 112 - 2 * m_progress), wrist(55, wristHeight);
        const QPainterPath forearm = limb(elbow, 6.8, wrist, 4.4);
        p.setBrush(mix(0.78));
        p.drawPath(forearm);

        // The stretch is felt under the forearm.
        p.setBrush(m_accent);
        p.drawPath(forearm.subtracted(forearm.translated(-1, -4.5)));

        p.setBrush(mix(0.46));
        p.drawPath(limb(shoulder, 9, elbow, 7.4));
        p.setPen(QPen(mix(0.36), 0.8));
        p.setBrush(mix(0.78));
        p.drawPath(palm(wristHeight));
        p.setPen(Qt::NoPen);
        p.restore();
    }

    if (m_guides) {
        for (const qreal side : {-1, 1}) {
            QTransform mirror;
            mirror.translate(50, 0);
            mirror.scale(side, 1);
            mirror.translate(-50, 0);
            ghost(p, mirror.map(palm(98)), mix(0.6));
        }
        QPainterPath shaft(QPointF(104, 78));
        shaft.lineTo(QPointF(104, 96));
        arrow(p, shaft, m_accent);
    }
}
