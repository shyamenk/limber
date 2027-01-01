#include "commandline.h"

#include <QTextStream>

#include "catalog.h"

namespace {

QString routineList() {
    QString list;
    for (const Routine &routine : Catalog::routines())
        list += "  " + routine.id.leftJustified(8) + routine.name + "\n";
    return list;
}

} // namespace

CommandLine::CommandLine(const QStringList &arguments) {
    if (arguments.isEmpty())
        return;
    const QString &command = arguments[0];
    if (command == "start" && arguments.size() == 1) {
        m_action = MissingRoutine;
        return;
    }
    const qsizetype expected = command == "start" ? 2 : 1;
    if (arguments.size() > expected) {
        m_action = UnknownCommand;
        m_unknown = arguments[expected];
    } else if (command == "start") {
        m_action = UnknownRoutine;
        m_unknown = arguments[1];
        for (const Routine &routine : Catalog::routines()) {
            if (routine.id == m_unknown) {
                m_action = Open;
                m_routine = routine.id;
            }
        }
    } else if (command == "--help" || command == "-h") {
        m_action = Help;
    } else if (command == "--version" || command == "-v") {
        m_action = Version;
    } else {
        m_action = UnknownCommand;
        m_unknown = command;
    }
}

int CommandLine::answer() const {
    QTextStream out(stdout), err(stderr);
    switch (m_action) {
    case Open:
        return 0;
    case Help:
        out << tr("Usage:") << "\n"
            << "  limber                  " << tr("Open Limber") << "\n"
            << "  limber start <routine>  " << tr("Open Limber and start a routine") << "\n\n"
            << tr("Routines:") << "\n"
            << routineList();
        return 0;
    case Version:
        out << "limber " << QCoreApplication::applicationVersion() << "\n";
        return 0;
    case UnknownCommand:
        err << "limber: " << tr("Unknown argument: %1").arg(m_unknown) << "\n"
            << tr("Run limber --help to see what it can do.") << "\n";
        return 1;
    case MissingRoutine:
        err << "limber: " << tr("Say which routine to start.") << "\n";
        break;
    case UnknownRoutine:
        err << "limber: " << tr("Unknown routine: %1").arg(m_unknown) << "\n";
        break;
    }
    err << tr("Routines:") << "\n" << routineList();
    return 1;
}
