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
QPainterPath limb(QPointF from, qreal fromRadius, QPointF to, qreal toRadius) {
    // Joining paths leaves corners on small curves, so join them large.
    constexpr qreal large = 20;
    from *= large, to *= large, fromRadius *= large, toRadius *= large;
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
    return QTransform::fromScale(1 / large, 1 / large)
        .map(sides.united(circle(from, fromRadius)).united(circle(to, toRadius)));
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
    // Leg exercises move the far leg instead, so the figure never turns around.
    if (m_mirrored && m_exercise != "seated-march" && m_exercise != "ankle-points") {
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
    else if (m_exercise == "twist")
        paintTwist(p);
    else if (m_exercise == "side-bend")
        paintSideBend(p);
    else if (m_exercise == "seated-march")
        paintSeatedMarch(p);
    else if (m_exercise == "neck-turn")
        paintNeckTurn(p);
    else if (m_exercise == "arm-across")
        paintArmAcross(p);
    else if (m_exercise == "overhead-reach")
        paintOverheadReach(p);
    else if (m_exercise == "finger-spread")
        paintFingerSpread(p);
    else if (m_exercise == "ankle-points")
        paintAnklePoints(p);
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

// The head from the front, turned to one side by this many degrees.
void Figure::paintHead(QPainter &p, const QTransform &place, qreal turn) const {
    const qreal across = qCos(qDegreesToRadians(turn)), forward = qSin(qDegreesToRadians(turn));
    p.setBrush(mix(0.62));
    for (const qreal side : {-1, 1})
        p.drawPath(place.map(circle({side * 12 * across, -25}, 2.6)));
    p.setBrush(mix(0.78));
    // The nose never leaves the face, however far the head turns.
    p.drawPath(place.map(circle({qMin(16 * forward, 12.2), -22}, 2.3)));
    p.drawPath(place.map(headFront()));
    // The near ear comes into view on the turned head.
    if (across < 0.97) {
        QPainterPath ear;
        ear.addEllipse(QPointF(-12 * across, -25), 2.1, 3);
        p.setBrush(mix(0.62));
        p.drawPath(place.map(ear));
    }
}

void Figure::paintFrontBody(QPainter &p, qreal tilt, qreal turn, bool neckWorks, bool armsRest) const {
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

    paintHead(p, place, turn);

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
    paintFrontBody(p, 34 * m_progress, 0, true, true);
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
    paintFrontBody(p, 0, 0, false, false);
    paintLap(p);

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

void Figure::paintLap(QPainter &p) const {
    p.setBrush(mix(0.28));
    for (const qreal side : {-1, 1})
        p.drawPath(limb({50 + side * 11, 122}, 13, {50 + side * 17, 146}, 14));
}

// The neck and torso from the front, with every point moved by place.
QPainterPath Figure::paintTrunk(QPainter &p, const std::function<QPointF(qreal, qreal)> &place) const {
    QPainterPath neck(place(-20, 70));
    neck.cubicTo(place(-9, 64), place(-8.5, 49), place(-8, 39));
    neck.lineTo(place(8, 39));
    neck.cubicTo(place(8.5, 49), place(9, 64), place(20, 70));
    neck.closeSubpath();
    p.setBrush(mix(0.66));
    p.drawPath(neck);

    const QList<QPointF> half{{0, 70}, {8, 68}, {16, 67.5}, {25, 70.5}, {27, 80}, {22, 94}, {20, 118}};
    QList<QPointF> outline;
    for (const QPointF &point : half)
        outline << place(point.x(), point.y());
    for (qsizetype i = half.size() - 1; i > 0; --i)
        outline << place(-half[i].x(), half[i].y());
    const QPainterPath torso = spline(outline);
    p.setBrush(mix(0.36));
    p.drawPath(torso);
    return torso;
}

void Figure::paintTwist(QPainter &p) const {
    p.translate(11, -9);
    p.scale(0.78, 0.78);
    const qreal turn = 45 * m_progress;
    const qreal across = qCos(qDegreesToRadians(turn)), forward = qSin(qDegreesToRadians(turn));
    // Where a point lands once the upper body has turned. Depth is how far
    // it is in front of the spine.
    auto turned = [&](qreal x, qreal depth, qreal y) { return QPointF(50 + x * across + depth * forward, y); };

    // The turn grows from still hips up to the shoulders, and a turned chest
    // looks narrower.
    const QPainterPath torso = paintTrunk(p, [&](qreal x, qreal y) {
        const qreal share = y < 62 ? 0 : qBound(0.0, (114 - y) / 36, 1.0);
        const qreal angle = qDegreesToRadians(turn * share);
        return QPointF(50 + x * qSqrt(qPow(qCos(angle), 2) + qPow(0.5 * qSin(angle), 2)), y);
    });

    // The twist is felt around the ribs.
    QPainterPath ribs;
    ribs.addRect(QRectF(0, 84, 100, 26));
    p.setBrush(m_accent);
    p.drawPath(torso.intersected(ribs).subtracted(torso.translated(10, 0).intersected(torso.translated(-10, 0))));
    paintLap(p);

    paintHead(p, headAt(0), turn);

    for (const qreal side : {-1, 1}) {
        p.setBrush(mix(0.46));
        p.drawPath(limb(turned(side * 25, 0, 79), 9, turned(side * 15, 20, 96), 6.8));
    }
    // The same arm stays on top when the picture is mirrored.
    const qreal below = m_mirrored ? 1 : -1;
    p.setPen(QPen(mix(0.36), 0.8));
    p.setBrush(mix(0.78));
    for (const qreal side : {below, -below})
        p.drawPath(limb(turned(side * 15, 20, 96), 5.8, turned(-side * 17, 9, 79), 4.6));
    p.setPen(Qt::NoPen);

    if (m_guides) {
        QPainterPath shaft;
        const QRectF orbit(2, 96, 96, 34);
        shaft.arcMoveTo(orbit, 245);
        shaft.arcTo(orbit, 245, 85);
        arrow(p, shaft, m_accent);
    }
}

void Figure::paintSideBend(QPainter &p) const {
    p.translate(8, -5);
    p.scale(0.74, 0.74);
    // The spine bends evenly from still hips up to the shoulders, and the
    // neck and head carry on in the same line.
    constexpr qreal hips = 116, bending = 46;
    auto spineAt = [&](qreal lean, qreal y) {
        const qreal height = hips - y, full = qMax(0.0001, qDegreesToRadians(lean));
        const qreal angle = full * qBound(0.0, height / bending, 1.0), radius = bending / full;
        const qreal straight = qMax(0.0, height - bending);
        QTransform place;
        place.translate(50 + radius * (1 - qCos(angle)) + straight * qSin(angle),
                        hips - qMin(height, 0.0) - radius * qSin(angle) - straight * qCos(angle));
        place.rotate(qRadiansToDegrees(angle));
        return place;
    };
    const qreal lean = 25 * m_progress;
    auto place = [&](qreal x, qreal y) { return spineAt(lean, y).map(QPointF(x, 0)); };

    const QPainterPath torso = paintTrunk(p, place);
    // The side the body leans away from is stretched.
    QList<QPointF> side;
    for (const QPointF &point : QList<QPointF>{{-30, 76}, {-28, 94}, {-26, 112}, {-9, 112}, {-9, 94}, {-15, 76}})
        side << place(point.x(), point.y());
    p.setBrush(m_accent);
    p.drawPath(torso.intersected(spline(side)));
    paintLap(p);

    paintHead(p, spineAt(lean, neckBase.y()), 0);

    // The arms hang, so one hand slides down as the other comes up.
    for (const qreal arm : {-1, 1}) {
        const QPointF shoulder = place(arm * 26, 78);
        const QPointF wrist = shoulder + QPointF(arm * 11, 39);
        p.setBrush(mix(0.78));
        p.drawPath(limb(wrist, 4.6, wrist + QPointF(0, 8), 4));
        p.setBrush(mix(0.46));
        p.drawPath(limb(shoulder, 8.5, wrist, 6));
    }

    if (m_guides) {
        ghost(p, headFront().translated(neckBase), mix(0.5));
        QPainterPath shaft;
        const QRectF orbit(50 - 107, hips - 107, 214, 214);
        shaft.arcMoveTo(orbit, 67);
        shaft.arcTo(orbit, 67, -17);
        arrow(p, shaft, m_accent);
    }
}

void Figure::paintSeatedMarch(QPainter &p) const {
    // The whole body from the side, clear of the chair's back.
    p.setBrush(mix(0.16));
    p.drawRoundedRect(QRectF(17, 34, 4, 38), 2, 2);
    p.drawRoundedRect(QRectF(17, 69, 43, 4.5), 2, 2);
    p.drawRoundedRect(QRectF(19, 70, 3.5, 28), 1.5, 1.5);
    p.drawRoundedRect(QRectF(54, 70, 3.5, 28), 1.5, 1.5);

    const QPointF hip(40, 62);
    auto thigh = [&](qreal lift) { return limb(hip, 7.5, hip + polar(27, -lift), 5.2); };
    auto shin = [&](qreal lift) {
        const QPointF knee = hip + polar(27, -lift), ankle = knee + QPointF(-0.5, 27);
        return limb(knee, 5.2, ankle, 3.2).united(limb(ankle + QPointF(0, 2), 3, ankle + QPointF(8.5, 3.6), 2));
    };
    auto leg = [&](bool lifts, const QColor &color) {
        const qreal lift = lifts ? 30 * m_progress : 0;
        p.setBrush(color);
        p.drawPath(shin(lift).united(thigh(lift)));
        if (lifts) {
            // The front of the hip and thigh does the lifting.
            p.setBrush(m_accent);
            p.drawPath(thigh(lift).subtracted(thigh(lift).translated(polar(5, 90 - lift))));
        }
    };

    p.save();
    p.translate(3, -1.5);
    leg(m_mirrored, mix(0.26));
    p.restore();

    p.setBrush(mix(0.66));
    p.drawPath(sleeve({41, 22}, 4.6, {39, 36}, 6));
    QTransform head;
    head.translate(43, 17);
    head.scale(0.62, 0.62);
    p.setBrush(mix(0.78));
    p.drawPath(head.map(headProfile({0, 0})));
    p.setBrush(mix(0.62));
    p.drawPath(head.map(circle({-2, 0.5}, 2.8)));
    p.setBrush(mix(0.36));
    p.drawPath(spline(
        {{34, 31}, {41, 31}, {48, 34}, {51, 42}, {49.5, 52}, {49, 66}, {40, 69.5}, {32, 66}, {31, 54}, {28.5, 42}}));
    leg(!m_mirrored, mix(0.42));

    // The hand holds the side of the seat.
    const QPointF elbow(33, 54), hand(39, 70);
    p.setBrush(mix(0.78));
    p.drawPath(limb(elbow, 3.7, hand, 3.1));
    p.setPen(QPen(mix(0.36), 0.5));
    p.setBrush(mix(0.52));
    p.drawPath(limb({38.5, 38}, 5.6, elbow, 4.4));
    p.setPen(Qt::NoPen);

    if (m_guides) {
        ghost(p, shin(0).united(thigh(0)), mix(0.5));
        QPainterPath shaft(QPointF(84, 62));
        shaft.lineTo(QPointF(84, 46));
        arrow(p, shaft, m_accent);
    }
}

void Figure::paintNeckTurn(QPainter &p) const {
    // The shoulders stay still, and the side the head turns away from is
    // stretched.
    paintFrontBody(p, 0, 62 * m_progress, true, true);
    if (m_guides) {
        QPainterPath shaft;
        const QRectF orbit(24, -8, 52, 16);
        shaft.arcMoveTo(orbit, 225);
        shaft.arcTo(orbit, 225, 100);
        arrow(p, shaft, m_accent);
    }
}

void Figure::paintArmAcross(QPainter &p) const {
    p.translate(11, -9);
    p.scale(0.78, 0.78);
    paintFrontBody(p, 0, 0, false, false);
    paintLap(p);

    // One arm crosses the chest, drawn in by the other hand.
    auto between = [&](const QPointF &from, const QPointF &to) { return from + (to - from) * m_progress; };
    const QPointF shoulder(25, 79), elbow = between({31, 103}, {53, 87}), hand = between({56, 109}, {86, 82});
    const QPointF helperElbow = between({80, 111}, {83, 109});
    const QPointF grip = shoulder + (elbow - shoulder) * 0.8;

    p.setBrush(mix(0.46));
    p.drawPath(limb({75, 79}, 9, helperElbow, 7));
    p.setPen(QPen(mix(0.36), 0.8));
    p.setBrush(mix(0.78));
    p.drawPath(limb(elbow, 6.2, hand, 4.4));
    p.setBrush(mix(0.46));
    const QPainterPath upper = limb(shoulder, 9, elbow, 7);
    p.drawPath(upper);
    p.setPen(Qt::NoPen);
    // The stretch is felt behind the shoulder.
    p.setBrush(m_accent);
    p.drawPath(upper.subtracted(upper.translated(5, 2.5)).intersected(circle(shoulder, 15)));

    p.setPen(QPen(mix(0.36), 0.8));
    p.setBrush(mix(0.7));
    p.drawPath(limb(helperElbow, 5.8, grip, 4.8));
    p.setPen(Qt::NoPen);

    if (m_guides) {
        QPainterPath shaft(QPointF(30, 62));
        shaft.lineTo(QPointF(70, 62));
        arrow(p, shaft.translated(0, 62), m_accent);
    }
}

void Figure::paintOverheadReach(QPainter &p) const {
    // Further away, so the raised arms fit.
    p.translate(16, 9);
    p.scale(0.68, 0.68);
    const qreal wristHeight = 9 - 12 * m_progress;
    constexpr qreal armLength = 40.5;

    for (const qreal side : {-1, 1}) {
        p.save();
        p.translate(50, 0);
        p.scale(side, 1);
        // The elbow bends outwards by whatever the reach leaves over.
        const QPointF shoulder(24, 77), wrist(7, wristHeight);
        const QPointF reach = wrist - shoulder;
        const qreal length = qSqrt(QPointF::dotProduct(reach, reach));
        const qreal out = qSqrt(qMax(0.0, armLength * armLength - length * length / 4));
        const QPointF elbow = shoulder + reach / 2 + QPointF(-reach.y(), reach.x()) / length * out;
        p.setBrush(mix(0.78));
        p.drawPath(limb(elbow, 6, wrist, 4.2));
        p.setBrush(mix(0.46));
        p.drawPath(limb(shoulder, 8.5, elbow, 6.6));
        p.restore();
    }

    const QPainterPath torso = paintTrunk(p, [](qreal x, qreal y) { return QPointF(50 + x, y); });
    // The stretch is felt along the upper sides of the ribs.
    QPainterPath ribs;
    ribs.addRect(QRectF(0, 78, 100, 28));
    p.setBrush(m_accent);
    p.drawPath(torso.intersected(ribs).subtracted(torso.translated(7, 0).intersected(torso.translated(-7, 0))));
    paintLap(p);
    paintHead(p, headAt(0), 0);

    // Interlaced fingers with the palms to the ceiling.
    p.setPen(QPen(mix(0.36), 0.8));
    p.setBrush(mix(0.78));
    p.drawRoundedRect(QRectF(38, wristHeight - 7, 24, 8), 3.5, 3.5);
    for (int finger = 0; finger < 5; ++finger)
        p.drawRoundedRect(QRectF(42.5 + finger * 3, wristHeight - 7, 3, 8), 1.5, 1.5);
    p.setPen(Qt::NoPen);

    if (m_guides) {
        QPainterPath shaft(QPointF(106, 32));
        shaft.lineTo(QPointF(106, 6));
        arrow(p, shaft, m_accent);
    }
}

void Figure::paintFingerSpread(QPainter &p) const {
    for (const qreal side : {-1, 1}) {
        p.save();
        p.translate(50 + side * 25, 72);
        // Seen from the palm side, with the thumbs towards the middle.
        p.scale(-side, 1);

        p.setBrush(mix(0.78));
        p.drawPath(limb({0, 34}, 7.5, {0, 2}, 5.6));
        p.setBrush(mix(0.36));
        p.drawPath(sleeve({0, 34}, 11, {0, 17}, 9));

        const QPainterPath palm =
            spline({{-5, 3}, {-9, -5}, {-10, -14}, {-9, -22}, {0, -24}, {9, -22}, {9.5, -13}, {7.5, -4}, {5, 3}});
        struct Finger {
            QPointF knuckle;
            qreal length;
            qreal spread;
        };
        // From the little finger to the index finger.
        const QList<Finger> fingers{
            {{-7.6, -20}, 14, -24}, {{-2.7, -22}, 19, -8}, {{2.5, -22}, 20, 7}, {{7.4, -20}, 17, 22}};
        // Each finger unfolds from the palm before it reaches up.
        const qreal folded = 11 * qMax(0.0, 1 - m_progress / 0.6), open = qMax(0.0, (m_progress - 0.4) / 0.6);
        auto straight = [&](const Finger &finger) {
            return limb(finger.knuckle, 2.7,
                        finger.knuckle + polar(finger.length * open + 0.9, finger.spread * m_progress - 90), 2.2);
        };
        p.setPen(QPen(mix(0.36), 0.6));
        p.setBrush(mix(0.78));
        for (const Finger &finger : fingers)
            p.drawPath(straight(finger));
        p.setPen(Qt::NoPen);
        p.drawPath(palm);

        // The stretch is felt across the palm.
        p.setBrush(m_accent);
        p.drawPath(spline({{-6, -7}, {-6.5, -17}, {0, -19.5}, {6, -17}, {5, -7}, {0, -4}}));

        // In a fist, the fingertips fold down over the palm.
        p.setPen(QPen(mix(0.36), 0.6));
        p.setBrush(mix(0.78));
        if (folded > 0.6)
            for (const Finger &finger : fingers)
                p.drawPath(limb(finger.knuckle, 2.7, finger.knuckle + QPointF(0, folded), 2.5));
        const QPointF base(6, -6), joint = base + polar(9, -62 + 32 * m_progress);
        const QPointF tip = joint + polar(9, -170 + 120 * m_progress);
        p.drawPath(limb(base, 3.8, joint, 3).united(limb(joint, 3, tip, 2.3)));
        p.setPen(Qt::NoPen);

        if (m_guides) {
            for (const qreal way : {-1, 1}) {
                QPainterPath shaft;
                const QRectF orbit(-49, -59, 98, 98);
                shaft.arcMoveTo(orbit, 90 - way * 4);
                shaft.arcTo(orbit, 90 - way * 4, -way * 18);
                arrow(p, shaft, m_accent);
            }
        }
        p.restore();
    }
}

void Figure::paintAnklePoints(QPainter &p) const {
    // The lower legs from the side, with one held out straight off the floor.
    p.setBrush(mix(0.16));
    p.drawRoundedRect(QRectF(-10, 48, 34, 6), 3, 3);
    p.drawRoundedRect(QRectF(14, 50, 5, 46), 2, 2);

    const QPainterPath foot = spline(
        {{-5, -5}, {-7, 2}, {-6, 8}, {1, 9}, {9, 7.6}, {18, 9}, {25, 8.4}, {26, 5}, {20, 1.5}, {12, -1.5}, {5, -6}});
    auto footAt = [&](const QPointF &ankle, qreal degrees) {
        QTransform place;
        place.translate(ankle.x(), ankle.y());
        place.rotate(degrees);
        return place.map(foot).united(circle(ankle, 5.8));
    };
    const QPointF hip(-14, 37), knee(26, 39), raised(65, 47), rested(31, 85);
    // Toes start drawn back towards the shin and end pointing away.
    const qreal back = -98, away = -18;

    auto leg = [&](bool lifts, qreal shade, qreal skin) {
        const QPointF ankle = lifts ? raised : rested;
        p.setBrush(mix(skin));
        p.drawPath(footAt(ankle, lifts ? back + (away - back) * m_progress : 0));
        const QPainterPath calf = limb(knee, 9.5, ankle, 5.8);
        p.drawPath(calf);
        const QPainterPath trouser = sleeve(knee, 10, knee + (ankle - knee) * 0.72, 7.2).united(circle(knee, 10));
        p.setBrush(mix(shade));
        p.drawPath(trouser.united(limb(hip, 13, knee, 10)));
        if (lifts) {
            // The calf is stretched, then works.
            QPainterPath below;
            below.addRect(QRectF(33, 0, 40, 100));
            p.setBrush(m_accent);
            p.drawPath(calf.subtracted(calf.translated(1, -5)).intersected(below));
        }
    };
    p.save();
    p.translate(4, -2);
    leg(m_mirrored, 0.26, 0.6);
    p.restore();
    leg(!m_mirrored, 0.42, 0.78);

    if (m_guides) {
        ghost(p, footAt(m_mirrored ? raised + QPointF(4, -2) : raised, back), mix(0.5));
        QPainterPath shaft;
        const QRectF orbit(raised.x() - 32, raised.y() - 32, 64, 64);
        shaft.arcMoveTo(orbit, 72);
        shaft.arcTo(orbit, 72, -50);
        arrow(p, shaft, m_accent);
    }
}
