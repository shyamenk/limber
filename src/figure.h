#pragma once

#include <QColor>
#include <QPainterPath>
#include <QQuickPaintedItem>
#include <QTransform>
#include <functional>

// Draws one exercise, blended between its start pose (progress 0) and its
// hold pose (progress 1).
class Figure : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(QString exercise MEMBER m_exercise NOTIFY changed)
    Q_PROPERTY(qreal progress MEMBER m_progress NOTIFY changed)
    Q_PROPERTY(bool guides MEMBER m_guides NOTIFY changed)
    Q_PROPERTY(bool mirrored MEMBER m_mirrored NOTIFY changed)
    Q_PROPERTY(QColor foreground MEMBER m_foreground NOTIFY changed)
    Q_PROPERTY(QColor background MEMBER m_background NOTIFY changed)
    Q_PROPERTY(QColor accent MEMBER m_accent NOTIFY changed)

public:
    explicit Figure(QQuickItem *parent = nullptr);

    static void registerType();
    void paint(QPainter *painter) override;

signals:
    void changed();

private:
    QColor mix(qreal foreground) const;
    void paintSideBody(QPainter &p, const QPointF &head, const QPointF &shoulder, bool neckWorks) const;
    void paintHead(QPainter &p, const QTransform &place, qreal turn) const;
    void paintFrontBody(QPainter &p, qreal tilt, qreal turn, bool neckWorks, bool armsRest) const;
    void paintChinTuck(QPainter &p) const;
    void paintShoulderRolls(QPainter &p) const;
    void paintSideNeck(QPainter &p) const;
    void paintBladeSqueeze(QPainter &p) const;
    QPainterPath paintTrunk(QPainter &p, const std::function<QPointF(qreal, qreal)> &place) const;
    void paintLap(QPainter &p) const;
    void paintTwist(QPainter &p) const;
    void paintSideBend(QPainter &p) const;
    void paintSeatedMarch(QPainter &p) const;
    void paintWristStretch(QPainter &p, bool palmUp) const;
    void paintPalmsTogether(QPainter &p) const;
    void paintNeckTurn(QPainter &p) const;
    void paintArmAcross(QPainter &p) const;
    void paintOverheadReach(QPainter &p) const;
    void paintFingerSpread(QPainter &p) const;
    void paintAnklePoints(QPainter &p) const;

    QString m_exercise;
    qreal m_progress = 0;
    // The start outline and the arrow that show which way to move.
    bool m_guides = true;
    // The other side of a two-sided exercise.
    bool m_mirrored = false;
    QColor m_foreground = Qt::white;
    QColor m_background = Qt::black;
    QColor m_accent = Qt::yellow;
};
