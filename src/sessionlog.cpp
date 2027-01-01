#include "sessionlog.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

SessionLog::SessionLog(const QString &path) : m_path(path) {
    if (m_path.isEmpty())
        m_path = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/limber/sessions.json";
    load();
}

// Returns whether the file may be written: never over one that can't be read
// or moved out of the way.
bool SessionLog::load() {
    QFile file(m_path);
    if (!file.exists()) {
        m_sessions.clear();
        return true;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        report(Unreadable, m_path);
        return false;
    }
    const QByteArray contents = file.readAll();
    if (file.error() != QFileDevice::NoError) {
        report(Unreadable, m_path);
        return false;
    }
    file.close();
    return parse(contents) || setAside();
}

bool SessionLog::parse(const QByteArray &contents) {
    const QJsonDocument document = QJsonDocument::fromJson(contents);
    if (!document.isArray())
        return false;
    QList<Session> sessions;
    for (const QJsonValue &value : document.array()) {
        const QJsonObject entry = value.toObject();
        const QDateTime started = QDateTime::fromString(entry["started"].toString(), Qt::ISODateWithMs);
        if (!started.isValid() || !entry["routine"].isString() || !entry["finished"].isBool())
            return false;
        sessions << Session{entry["routine"].toString(), started, entry["finished"].toBool()};
    }
    m_sessions = sessions;
    return true;
}

bool SessionLog::setAside() {
    const QFileInfo info(m_path);
    const QString base = info.absolutePath() + "/" + info.completeBaseName() + "-damaged";
    QString kept = base + ".json";
    for (int n = 2; QFileInfo::exists(kept); ++n)
        kept = QString("%1-%2.json").arg(base).arg(n);
    if (!QFile::rename(m_path, kept)) {
        report(Unreadable, m_path);
        return false;
    }
    report(Damaged, kept);
    return true;
}

void SessionLog::record(const QString &routine, const QDateTime &started, bool finished) {
    // Read again, in case another window has added to it since.
    const bool writable = load();
    m_sessions << Session{routine, started, finished};
    if (!writable)
        return;
    if (!save())
        report(Unwritable, m_path);
    else if (m_problem != Damaged)
        report(None, {});
}

bool SessionLog::save() const {
    QJsonArray entries;
    for (const Session &session : m_sessions)
        entries << QJsonObject{{"routine", session.routine},
                               {"started", session.started.toUTC().toString(Qt::ISODateWithMs)},
                               {"finished", session.finished}};
    if (!QDir().mkpath(QFileInfo(m_path).absolutePath()))
        return false;
    QSaveFile file(m_path);
    file.setDirectWriteFallback(false);
    return file.open(QIODevice::WriteOnly) && file.write(QJsonDocument(entries).toJson()) >= 0 && file.commit();
}

int SessionLog::leastRecent(const QStringList &routines) const {
    int oldest = 0;
    QDateTime oldestTime;
    for (int i = 0; i < routines.size(); ++i) {
        QDateTime last;
        for (const Session &session : m_sessions)
            if (session.finished && session.routine == routines[i] && (!last.isValid() || session.started > last))
                last = session.started;
        if (!last.isValid())
            return i;
        if (!oldestTime.isValid() || last < oldestTime) {
            oldest = i;
            oldestTime = last;
        }
    }
    return oldest;
}

int SessionLog::finishedInWeekOf(const QDate &today, Qt::DayOfWeek firstDay) const {
    const QDate start = today.addDays(-((today.dayOfWeek() - firstDay + 7) % 7));
    int count = 0;
    for (const Session &session : m_sessions) {
        const QDate day = session.started.toLocalTime().date();
        if (session.finished && day >= start && day < start.addDays(7))
            ++count;
    }
    return count;
}

void SessionLog::report(Problem problem, const QString &path) {
    m_problem = problem;
    m_problemPath = path;
}
