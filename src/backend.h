#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <QVariantList>

#include "catalog.h"

// The routines to choose from, and the session that runs one.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList routines READ routines NOTIFY textsChanged)
    Q_PROPERTY(int selected READ selected NOTIFY changed)
    Q_PROPERTY(bool active READ active NOTIFY changed)
    Q_PROPERTY(bool finished READ finished NOTIFY changed)
    Q_PROPERTY(bool paused READ paused NOTIFY changed)
    Q_PROPERTY(bool animated READ animated NOTIFY changed)
    Q_PROPERTY(QString phase READ phase NOTIFY changed)
    Q_PROPERTY(QVariantMap exercise READ exercise NOTIFY exerciseChanged)
    Q_PROPERTY(int position READ position NOTIFY exerciseChanged)
    Q_PROPERTY(int side READ side NOTIFY changed)
    Q_PROPERTY(int repetition READ repetition NOTIFY changed)
    Q_PROPERTY(int secondsLeft READ secondsLeft NOTIFY changed)
    Q_PROPERTY(qreal progress READ progress NOTIFY changed)

public:
    // Without a clock nothing moves until advance() is called, as tests do.
    explicit Backend(bool clock = true, QObject *parent = nullptr);

    QVariantList routines() const;
    int selected() const { return m_selected; }
    bool active() const { return !m_steps.isEmpty(); }
    bool finished() const { return m_finished; }
    bool paused() const { return m_paused; }
    bool animated() const { return m_animated; }
    QString phase() const;
    QVariantMap exercise() const;
    int position() const { return active() ? step().exercise + 1 : 0; }
    int side() const { return active() ? step().side : 1; }
    int repetition() const { return active() ? step().repetition : 1; }
    int secondsLeft() const;
    qreal progress() const;

    Q_INVOKABLE void select(int routine);
    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void togglePaused();
    Q_INVOKABLE void toggleAnimated();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    void advance(double seconds);
    // The language changed.
    void retranslate();

signals:
    void changed();
    void exerciseChanged();
    void textsChanged();

private:
    enum Phase { Ready, Move, Hold, Release };
    struct Step {
        int exercise;
        Phase phase;
        double seconds;
        int side = 1;
        int repetition = 1;
    };

    const Step &step() const { return m_steps[m_step]; }
    void goToExercise(int exercise);
    void end(bool finished);
    void updateClock();

    QList<Routine> m_routines = Catalog::routines();
    int m_selected = 0;
    QList<Step> m_steps;
    int m_step = 0;
    double m_elapsed = 0;
    bool m_finished = false;
    bool m_paused = false;
    bool m_animated = true;
    bool m_clock;
    QTimer m_timer;
    QElapsedTimer m_sinceTick;
};
