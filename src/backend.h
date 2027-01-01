#pragma once

#include <QDateTime>
#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <QVariantList>

#include "catalog.h"
#include "sessionlog.h"

// The routines to choose from, and the session that runs one.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList routines READ routines NOTIFY textsChanged)
    Q_PROPERTY(QVariantList sources READ sources NOTIFY textsChanged)
    Q_PROPERTY(bool safetyAccepted READ safetyAccepted NOTIFY changed)
    Q_PROPERTY(int selected READ selected NOTIFY changed)
    Q_PROPERTY(bool active READ active NOTIFY changed)
    Q_PROPERTY(bool finished READ finished NOTIFY changed)
    Q_PROPERTY(bool paused READ paused NOTIFY changed)
    Q_PROPERTY(bool animated READ animated NOTIFY changed)
    Q_PROPERTY(bool muted READ muted NOTIFY changed)
    Q_PROPERTY(int finishedThisWeek READ finishedThisWeek NOTIFY logChanged)
    Q_PROPERTY(QString logProblem READ logProblem NOTIFY logChanged)
    Q_PROPERTY(QString phase READ phase NOTIFY changed)
    Q_PROPERTY(QVariantMap exercise READ exercise NOTIFY exerciseChanged)
    Q_PROPERTY(int position READ position NOTIFY exerciseChanged)
    Q_PROPERTY(int side READ side NOTIFY changed)
    Q_PROPERTY(int repetition READ repetition NOTIFY changed)
    Q_PROPERTY(int secondsLeft READ secondsLeft NOTIFY changed)
    Q_PROPERTY(qreal progress READ progress NOTIFY changed)

public:
    // Without a clock nothing moves until advance() is called, as tests do.
    // Settings and the session log are kept in the given files, or the user's
    // own.
    explicit Backend(bool clock = true, const QString &settings = {}, const QString &log = {},
                     QObject *parent = nullptr);
    // Quitting during a session ends it early.
    ~Backend() override;

    QVariantList routines() const;
    // Every source once, with the exercises it covers.
    QVariantList sources() const;
    bool safetyAccepted() const { return m_safetyAccepted; }
    int selected() const { return m_selected; }
    bool active() const { return !m_steps.isEmpty(); }
    bool finished() const { return m_finished; }
    bool paused() const { return m_paused; }
    bool animated() const { return m_animated; }
    bool muted() const { return m_muted; }
    int finishedThisWeek() const;
    QString logProblem() const;
    QString phase() const;
    QVariantMap exercise() const;
    int position() const { return active() ? step().exercise + 1 : 0; }
    int side() const { return active() ? step().side : 1; }
    int repetition() const { return active() ? step().repetition : 1; }
    int secondsLeft() const;
    qreal progress() const;

    Q_INVOKABLE void select(int routine);
    // No session starts until the safety note is accepted.
    Q_INVOKABLE void acceptSafety();
    Q_INVOKABLE void start();
    // Starts the routine with this id, or once the safety note is accepted.
    void startRoutine(const QString &id);
    Q_INVOKABLE void stop();
    Q_INVOKABLE void togglePaused();
    Q_INVOKABLE void toggleAnimated();
    Q_INVOKABLE void toggleMuted();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    void advance(double seconds);
    // The language changed.
    void retranslate();

signals:
    void changed();
    void exerciseChanged();
    void started();
    void logChanged();
    void textsChanged();
    // Time to hold or to release, unless muted.
    void tone(const QString &tone);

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
    void record(bool finished);
    void selectLeastRecent();
    void updateClock();
    void sound(const QString &name);

    QList<Routine> m_routines = Catalog::routines();
    int m_selected = 0;
    QList<Step> m_steps;
    int m_step = 0;
    double m_elapsed = 0;
    bool m_finished = false;
    bool m_paused = false;
    bool m_animated = true;
    bool m_muted = false;
    bool m_safetyAccepted = false;
    bool m_startOnceAccepted = false;
    QString m_settings;
    SessionLog m_log;
    QDateTime m_startedAt;
    bool m_clock;
    QTimer m_timer;
    QElapsedTimer m_sinceTick;
};
