#pragma once

#include <QDateTime>
#include <QList>
#include <QString>

// The sessions done so far, kept only on this computer as a JSON file.
class SessionLog {
public:
    enum Problem { None, Damaged, Unreadable, Unwritable };

    // Kept in the given file, or the user's own.
    explicit SessionLog(const QString &path = {});

    void record(const QString &routine, const QDateTime &started, bool finished);
    // The routine finished longest ago, where never counts as longest and the
    // first of equals wins.
    int leastRecent(const QStringList &routines) const;
    int finishedInWeekOf(const QDate &today, Qt::DayOfWeek firstDay) const;

    Problem problem() const { return m_problem; }
    // The file the problem is about.
    QString problemPath() const { return m_problemPath; }

private:
    struct Session {
        QString routine;
        QDateTime started;
        bool finished;
    };

    bool load();
    bool parse(const QByteArray &contents);
    bool setAside();
    bool save() const;
    void report(Problem problem, const QString &path);

    QString m_path;
    QList<Session> m_sessions;
    Problem m_problem = None;
    QString m_problemPath;
};
