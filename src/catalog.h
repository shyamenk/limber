#pragma once

#include <QCoreApplication>
#include <QList>
#include <QString>

struct Source {
    QString title;
    QString link;
};

struct Exercise {
    enum Type { Hold, Repeat };

    QString id;
    Type type;
    // Seconds to move into the hold and, again, out of it.
    double move;
    double hold;
    int repetitions;
    int sides;
    QString name;
    QString cue;
    QString mistake;
    QString feel;
    QString source;
    QString link;
    // Changes side after every repetition, rather than halfway.
    bool alternates = false;
    QString warning = {};
    // More sources it was checked against.
    QList<Source> others = {};

    // Goes around without stopping, rather than into a hold and back.
    bool circular() const { return hold == 0; }
    double seconds() const { return sides * repetitions * (2 * move + hold); }
};

struct Routine {
    QString id;
    QString name;
    QList<Exercise> exercises;

    // The gap before every exercise.
    static constexpr double gap = 5;
    double seconds() const;
};

// Every exercise, in the current language, so ask again when it changes.
class Catalog {
    Q_DECLARE_TR_FUNCTIONS(Catalog)

public:
    static QList<Routine> routines();
};
