#include "backend.h"

#include <QDir>
#include <QEasingCurve>
#include <QLocale>
#include <QSettings>
#include <QStandardPaths>
#include <QtMath>

Backend::Backend(bool clock, const QString &settings, const QString &log, QObject *parent)
    : QObject(parent), m_settings(settings), m_log(log), m_clock(clock) {
    if (m_settings.isEmpty())
        m_settings = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/limber/settings.ini";
    const QSettings saved(m_settings, QSettings::IniFormat);
    m_muted = saved.value("muted", false).toBool();
    m_safetyAccepted = saved.value("safetyAccepted", false).toBool();
    m_timer.setInterval(16);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, [this] { advance(m_sinceTick.restart() / 1000.0); });
    selectLeastRecent();
}

Backend::~Backend() {
    if (active())
        record(false);
}

QVariantList Backend::routines() const {
    QVariantList list;
    for (const Routine &routine : m_routines)
        list << QVariantMap{{"name", routine.name}, {"minutes", qRound(routine.seconds() / 60)}};
    return list;
}

QVariantList Backend::sources() const {
    QList<Source> sources;
    QList<QStringList> covered;
    for (const Routine &routine : m_routines) {
        for (const Exercise &exercise : routine.exercises) {
            for (const Source &source : QList<Source>{{exercise.source, exercise.link}} + exercise.others) {
                qsizetype i = 0;
                while (i < sources.size() && sources[i].link != source.link)
                    ++i;
                if (i == sources.size()) {
                    sources << source;
                    covered << QStringList();
                }
                covered[i] << exercise.name;
            }
        }
    }
    QVariantList list;
    for (qsizetype i = 0; i < sources.size(); ++i)
        list << QVariantMap{{"title", sources[i].title},
                            {"link", sources[i].link},
                            {"exercises", QLocale().createSeparatedList(covered[i])}};
    return list;
}

int Backend::finishedThisWeek() const {
    return m_log.finishedInWeekOf(QDate::currentDate(), QLocale::system().firstDayOfWeek());
}

QString Backend::logProblem() const {
    QString path = m_log.problemPath();
    if (path.startsWith(QDir::homePath() + "/"))
        path.replace(0, QDir::homePath().size(), "~");
    switch (m_log.problem()) {
    case SessionLog::Damaged:
        return tr("Your session history was damaged. It is kept as %1, and a new one has started.").arg(path);
    case SessionLog::Unreadable:
        return tr("Your session history can't be read, so sessions aren't being saved: %1").arg(path);
    case SessionLog::Unwritable:
        return tr("Your last session couldn't be saved: %1").arg(path);
    case SessionLog::None:
        break;
    }
    return {};
}

QString Backend::phase() const {
    static const QStringList names{"ready", "move", "hold", "release"};
    return active() ? names[step().phase] : QString();
}

QVariantMap Backend::exercise() const {
    if (!active())
        return {};
    const QList<Exercise> &all = m_routines[m_selected].exercises;
    const Exercise &exercise = all[step().exercise];
    return {{"id", exercise.id},
            {"name", exercise.name},
            {"cue", exercise.cue},
            {"mistake", exercise.mistake},
            {"feel", exercise.feel},
            {"warning", exercise.warning},
            {"sides", exercise.sides},
            {"repetitions", exercise.repetitions},
            {"circular", exercise.circular()},
            {"count", all.size()}};
}

int Backend::secondsLeft() const {
    return active() ? qCeil(step().seconds - m_elapsed) : 0;
}

qreal Backend::progress() const {
    if (!active() || step().phase == Ready)
        return 0;
    if (step().phase == Hold)
        return 1;
    const qreal done = qBound(0.0, m_elapsed / step().seconds, 1.0);
    if (m_routines[m_selected].exercises[step().exercise].circular())
        return (done + (step().phase == Release ? 1 : 0)) / 2;
    const qreal eased = QEasingCurve(QEasingCurve::InOutSine).valueForProgress(done);
    return step().phase == Move ? eased : 1 - eased;
}

void Backend::select(int routine) {
    if (active() || routine < 0 || routine >= m_routines.size())
        return;
    m_selected = routine;
    emit changed();
}

void Backend::acceptSafety() {
    m_safetyAccepted = true;
    QSettings(m_settings, QSettings::IniFormat).setValue("safetyAccepted", true);
    emit changed();
    if (m_startOnceAccepted) {
        m_startOnceAccepted = false;
        start();
    }
}

void Backend::startRoutine(const QString &id) {
    for (int i = 0; i < m_routines.size(); ++i) {
        if (m_routines[i].id == id) {
            select(i);
            m_startOnceAccepted = !m_safetyAccepted;
            start();
            return;
        }
    }
}

void Backend::start() {
    if (active() || !m_safetyAccepted)
        return;
    const QList<Exercise> &exercises = m_routines[m_selected].exercises;
    for (int i = 0; i < exercises.size(); ++i) {
        const Exercise &exercise = exercises[i];
        m_steps << Step{i, Ready, Routine::gap};
        for (int n = 0; n < exercise.sides * exercise.repetitions; ++n) {
            const int side = 1 + (exercise.alternates ? n % exercise.sides : n / exercise.repetitions);
            const int repetition = 1 + (exercise.alternates ? n / exercise.sides : n % exercise.repetitions);
            m_steps << Step{i, Move, exercise.move, side, repetition};
            if (exercise.hold > 0)
                m_steps << Step{i, Hold, exercise.hold, side, repetition};
            m_steps << Step{i, Release, exercise.move, side, repetition};
        }
    }
    m_startedAt = QDateTime::currentDateTimeUtc();
    m_step = 0;
    m_elapsed = 0;
    m_finished = false;
    m_paused = false;
    emit started();
    updateClock();
    emit exerciseChanged();
    emit changed();
}

void Backend::stop() {
    if (active())
        end(false);
}

void Backend::togglePaused() {
    if (!active())
        return;
    m_paused = !m_paused;
    updateClock();
    emit changed();
}

void Backend::toggleAnimated() {
    m_animated = !m_animated;
    emit changed();
}

void Backend::toggleMuted() {
    m_muted = !m_muted;
    QSettings(m_settings, QSettings::IniFormat).setValue("muted", m_muted);
    emit changed();
}

void Backend::sound(const QString &name) {
    if (!m_muted)
        emit tone(name);
}

void Backend::next() {
    if (active())
        goToExercise(step().exercise + 1);
}

void Backend::previous() {
    if (active())
        goToExercise(qMax(0, step().exercise - 1));
}

void Backend::advance(double seconds) {
    if (!active() || m_paused)
        return;
    const int exercise = step().exercise;
    m_elapsed += seconds;
    while (m_elapsed >= step().seconds) {
        // What is left over counts towards the next step, so no time is lost.
        m_elapsed -= step().seconds;
        const bool circular = m_routines[m_selected].exercises[step().exercise].circular();
        const bool last = m_step + 1 == m_steps.size();
        // Something that never stops to hold has a tone to begin and to end.
        if (circular && step().phase == Ready)
            sound("hold");
        else if (circular && (last || m_steps[m_step + 1].phase == Ready))
            sound("release");
        if (last) {
            end(true);
            return;
        }
        ++m_step;
        if (step().phase == Hold)
            sound("hold");
        else if (step().phase == Release && !circular)
            sound("release");
    }
    if (step().exercise != exercise)
        emit exerciseChanged();
    emit changed();
}

void Backend::retranslate() {
    m_routines = Catalog::routines();
    emit textsChanged();
    emit logChanged();
    emit exerciseChanged();
}

void Backend::goToExercise(int exercise) {
    for (int i = 0; i < m_steps.size(); ++i) {
        if (m_steps[i].exercise == exercise) {
            m_step = i;
            m_elapsed = 0;
            emit exerciseChanged();
            emit changed();
            return;
        }
    }
    end(true);
}

void Backend::record(bool finished) {
    m_log.record(m_routines[m_selected].id, m_startedAt, finished);
    emit logChanged();
}

void Backend::selectLeastRecent() {
    QStringList ids;
    for (const Routine &routine : m_routines)
        ids << routine.id;
    m_selected = m_log.leastRecent(ids);
}

void Backend::end(bool finished) {
    record(finished);
    m_steps.clear();
    m_step = 0;
    m_elapsed = 0;
    m_paused = false;
    m_finished = finished;
    // Ready for the next break. One ended early stays chosen, to start again.
    if (finished)
        selectLeastRecent();
    updateClock();
    emit exerciseChanged();
    emit changed();
}

void Backend::updateClock() {
    if (m_clock && active() && !m_paused) {
        m_sinceTick.start();
        m_timer.start();
    } else {
        m_timer.stop();
    }
}
