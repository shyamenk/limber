#pragma once

#include <QCoreApplication>
#include <QStringList>

// What `limber` was asked to do: open, open and start a routine, or only
// answer in the terminal.
class CommandLine {
    Q_DECLARE_TR_FUNCTIONS(CommandLine)

public:
    // The arguments after the program's name.
    explicit CommandLine(const QStringList &arguments);

    bool opensWindow() const { return m_action == Open; }
    // The routine to start, or empty to let the user choose.
    QString routine() const { return m_routine; }
    // Prints the help, the version or what was wrong, and returns the exit code.
    int answer() const;

private:
    enum Action { Open, Help, Version, UnknownCommand, MissingRoutine, UnknownRoutine };

    Action m_action = Open;
    QString m_routine;
    QString m_unknown;
};
