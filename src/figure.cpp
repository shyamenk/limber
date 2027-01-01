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

// The hand seen from the thumb side, palm up, pointing right from the wrist.
struct Hand {
    QPainterPath outline;
    QPainterPath thumb;
};

Hand sideHand(const QPointF &wrist, qreal degrees) {
    QTransform place;
    place.translate(wrist.x(), wrist.y());
    place.rotate(degrees);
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
    const QPainterPath thumb = limb({5, 0}, 3.9, {13, -2.6}, 2.9).united(limb({13, -2.6}, 2.9, {20, -3}, 2.2));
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
    if (m_exercise == "chin-tuck")
        paintChinTuck(p);
    else if (m_exercise == "wrist-palm-up")
        paintWristPalmUp(p);
}

void Figure::paintChinTuck(QPainter &p) const {
    const QPointF startHead(63, 35), holdHead(52, 34);
    const QPointF head = startHead + (holdHead - startHead) * m_progress;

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
    p.setBrush(m_accent);
    p.drawPath(band.intersected(neck));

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
    p.drawPath(limb({46, 79}, 10, {45, 118}, 7.6));

    if (m_guides) {
        ghost(p, headProfile(startHead), mix(0.5));
        QPainterPath shaft(QPointF(92, 35));
        shaft.lineTo(QPointF(81, 35));
        arrow(p, shaft, m_accent);
    }
}

void Figure::paintWristPalmUp(QPainter &p) const {
    p.translate(0, -10);
    const QPointF wrist(49, 36);
    const qreal bend = 76 * m_progress;
    const Hand hand = sideHand(wrist, bend);

    // The helping hand comes from behind and holds the fingers all the way.
    const QPointF grip = wrist + polar(26, bend);
    const QPointF helperWrist = grip + QPointF(-15, 15) + QPointF(-3, -6) * m_progress;
    const QPainterPath helperArm = limb({-20, 112}, 12, helperWrist, 5.4);
    p.setBrush(mix(0.5));
    p.drawPath(helperArm.united(limb(helperWrist, 5.4, grip, 7.2)));
    p.setBrush(mix(0.28));
    p.drawPath(sleeve({-20, 112}, 15, QPointF(-20, 112) + (helperWrist - QPointF(-20, 112)) * 0.6, 10));

    const QPainterPath forearm = limb({-12, 37}, 11, wrist, 5);
    p.setBrush(mix(0.78));
    p.drawPath(forearm.united(hand.outline).united(circle(wrist, 5.3)));

    // The stretch is felt along the palm side of the forearm.
    QPainterPath band = spline({{18, 20}, {34, 24}, {46, 29}, {46, 33.5}, {34, 32.5}, {18, 31.5}});
    p.setBrush(m_accent);
    p.drawPath(band.intersected(forearm));

    p.setBrush(mix(0.68));
    p.drawPath(hand.thumb);

    // Its fingers wrap over the palm side, so only their ends show.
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
        ghost(p, sideHand(wrist, 0).outline, mix(0.5));
        QPainterPath shaft;
        const QRectF orbit(wrist.x() - 43, wrist.y() - 43, 86, 86);
        shaft.arcMoveTo(orbit, -14);
        shaft.arcTo(orbit, -14, -40);
        arrow(p, shaft, m_accent);
    }
}
