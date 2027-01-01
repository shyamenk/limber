#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainter>
#include <QProcess>
#include <QLocalServer>
#include <QLocalSocket>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
#include "catalog.h"
#include "figure.h"
#include "sessionlog.h"
#include "theme.h"
#include "tones.h"
#include "translator.h"

namespace {

bool write(const QString &path, const QByteArray &contents) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size();
}

int lines(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll().count('\n') : 0;
}

// The window's item with this objectName. What a Repeater, ListView or Loader
// makes isn't a QObject child of the window, so findChild never finds it; walk
// the items instead. Popups aren't items: find those with findChild.
QQuickItem *item(QQuickItem *from, const QString &name) {
    for (auto *child : from->childItems()) {
        if (child->objectName() == name)
            return child;
        if (auto *found = item(child, name))
            return found;
    }
    return nullptr;
}

// A hyprctl that answers with response.json beside it and counts its calls.
QString fakeHyprctl(const QString &directory) {
    const QString command = directory + "/hyprctl";
    write(command, "#!/bin/bash\necho >> '" + directory.toUtf8() + "/calls'\ncat '" + directory.toUtf8()
                       + "/response.json'\n");
    QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    return command;
}

QJsonObject readCatalog(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
}

// The placeholders in a text, sorted: %1 to %99, and the count (%n, %Ln).
QStringList placeholders(const QString &text) {
    static const QRegularExpression placeholder("%L?(?:[1-9][0-9]?|n)");
    QStringList found;
    for (auto it = placeholder.globalMatch(text); it.hasNext();)
        found << it.next().captured();
    found.sort();
    return found;
}

// Every text the sources hand to qsTr() or tr(), and whether a call passes it
// a count. It walks the code a token at a time, so a string never hides a
// comment or the other way round, C++'s adjacent literals join, and QML's
// single quotes count. A text that isn't a literal can't be in a catalog.
QMap<QString, bool> translatables(const QString &folder, QStringList *problems) {
    QMap<QString, bool> found;
    for (const QFileInfo &info : QDir(folder).entryInfoList({"*.qml", "*.js", "*.cpp", "*.h"}, QDir::Files)) {
        QFile file(info.filePath());
        if (!file.open(QIODevice::ReadOnly))
            continue;
        const QString code = QString::fromUtf8(file.readAll());
        qsizetype i = 0;
        auto literal = [&](QString *text) {
            const QChar quote = code[i++];
            for (; i < code.size() && code[i] != quote; ++i) {
                if (code[i] == '\\' && i + 1 < code.size()) {
                    const QChar escaped = code[++i];
                    const int digits = escaped == 'u' ? 4 : escaped == 'x' ? 2 : 0;
                    bool hex = false;
                    const ushort unit = code.mid(i + 1, digits).toUShort(&hex, 16);
                    if (digits && hex) {
                        *text += QChar(unit);
                        i += digits;
                    } else {
                        *text += escaped == 'n' ? QChar('\n') : escaped == 't' ? QChar('\t') : escaped;
                    }
                } else {
                    *text += code[i];
                }
            }
            ++i;
        };
        auto skipSpace = [&] {
            while (i < code.size() && code[i].isSpace())
                ++i;
        };
        while (i < code.size()) {
            const QChar c = code[i];
            if (code.mid(i, 2) == "//") {
                i = code.indexOf('\n', i);
                if (i < 0)
                    break;
            } else if (code.mid(i, 2) == "/*") {
                i = code.indexOf("*/", i + 2);
                if (i < 0)
                    break;
                i += 2;
            } else if (c == '"' || c == '\'') {
                QString skipped;
                literal(&skipped);
            } else if (c.isLetter() || c == '_') {
                const qsizetype start = i;
                while (i < code.size() && (code[i].isLetterOrNumber() || code[i] == '_'))
                    ++i;
                const QString word = code.mid(start, i - start);
                skipSpace();
                if ((word != "qsTr" && word != "tr") || i >= code.size() || code[i] != '(')
                    continue;
                ++i;
                skipSpace();
                if (i >= code.size() || (code[i] != '"' && code[i] != '\'')) {
                    *problems << info.fileName() + ": not a literal: " + code.mid(start, 40);
                    continue;
                }
                QString text;
                do {
                    literal(&text);
                    skipSpace();
                } while (i < code.size() && code[i] == '"');
                // The arguments after the text, to the call's closing parenthesis.
                int depth = 0, commas = 0;
                while (i < code.size()) {
                    const QChar d = code[i];
                    if (d == '"' || d == '\'') {
                        QString skipped;
                        literal(&skipped);
                        continue;
                    }
                    if (d == '(' || d == '[' || d == '{')
                        ++depth;
                    else if ((d == ')' || d == ']' || d == '}') && depth-- == 0)
                        break;
                    else if (d == ',' && depth == 0)
                        ++commas;
                    ++i;
                }
                found[text] = found.value(text) || commas >= 2;
            } else {
                ++i;
            }
        }
    }
    return found;
}

QImage draw(const QString &exercise, qreal progress, const QColor &foreground = Qt::white,
            const QColor &background = Qt::black, bool guides = false, bool mirrored = false) {
    Figure figure;
    figure.setSize({300, 300});
    figure.setProperty("exercise", exercise);
    figure.setProperty("progress", progress);
    figure.setProperty("foreground", foreground);
    figure.setProperty("background", background);
    figure.setProperty("accent", QColor(Qt::red));
    figure.setProperty("guides", guides);
    figure.setProperty("mirrored", mirrored);
    QImage image(300, 300, QImage::Format_ARGB32_Premultiplied);
    image.fill(background);
    QPainter painter(&image);
    figure.paint(&painter);
    return image;
}

// Settings of someone who has accepted the safety note.
QString acceptedSettings(const QTemporaryDir &dir) {
    const QString path = dir.filePath("settings.ini");
    if (!QFile::exists(path))
        write(path, "[General]\nsafetyAccepted=true\n");
    return path;
}

int pixels(const QImage &image, const QColor &color) {
    int found = 0;
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x)
            found += image.pixelColor(x, y) == color;
    return found;
}

struct Run {
    int code;
    QString out;
    QString err;
};

// Runs the app itself with its files in `home`, and without a display unless
// it is to open a window: then it presses `keys`, takes a picture and quits.
Run runLimber(const QStringList &arguments, const QString &home, bool window = false, const QString &keys = {}) {
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    for (const char *name : {"DISPLAY", "WAYLAND_DISPLAY", "QT_QPA_PLATFORM"})
        environment.remove(name);
    environment.insert("XDG_CONFIG_HOME", home + "/config");
    environment.insert("XDG_DATA_HOME", home + "/data");
    if (window) {
        environment.insert("QT_QPA_PLATFORM", "offscreen");
        environment.insert("OMARCHY_LOOK_SCREENSHOT", home + "/window.png");
        environment.insert("OMARCHY_LOOK_KEYS", keys);
        environment.insert("OMARCHY_LOOK_DELAY_MS", "300");
    }
    QProcess process;
    process.setProcessEnvironment(environment);
    process.start(LIMBER_BINARY, arguments);
    if (!process.waitForFinished(20000) || process.exitStatus() != QProcess::NormalExit)
        return {-1, {}, process.errorString()};
    return {process.exitCode(), QString::fromUtf8(process.readAllStandardOutput()),
            QString::fromUtf8(process.readAllStandardError())};
}

// The routines of the sessions a run recorded: one still going when the app
// quits is recorded too, so this tells what it started.
QStringList startedRoutines(const QString &home) {
    QFile file(home + "/data/limber/sessions.json");
    QStringList routines;
    if (file.open(QIODevice::ReadOnly))
        for (const QJsonValue &entry : QJsonDocument::fromJson(file.readAll()).array())
            routines << entry["routine"].toString();
    return routines;
}

} // namespace

class LimberTests : public QObject {
    Q_OBJECT

    void exercises_data() {
        QTest::addColumn<QString>("exercise");
        QTest::newRow("chin tuck") << "chin-tuck";
        QTest::newRow("shoulder rolls") << "shoulder-rolls";
        QTest::newRow("side neck stretch") << "side-neck";
        QTest::newRow("shoulder-blade squeeze") << "blade-squeeze";
        QTest::newRow("palm-up wrist stretch") << "wrist-palm-up";
        QTest::newRow("back-of-forearm stretch") << "wrist-palm-down";
        QTest::newRow("palms-together stretch") << "palms-together";
        QTest::newRow("upper-body twist") << "twist";
        QTest::newRow("side bend") << "side-bend";
        QTest::newRow("seated march") << "seated-march";
        QTest::newRow("neck turn") << "neck-turn";
        QTest::newRow("arm across chest") << "arm-across";
        QTest::newRow("overhead reach") << "overhead-reach";
        QTest::newRow("finger spread") << "finger-spread";
        QTest::newRow("ankle points") << "ankle-points";
    }

private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); QQuickStyle::setStyle("Material"); Figure::registerType(); }

    // Each test starts with the safety note accepted and without a history,
    // which would change what is chosen.
    void init() {
        const QString config = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/limber";
        QVERIFY(QDir().mkpath(config));
        QVERIFY(write(config + "/settings.ini", "[General]\nsafetyAccepted=true\n"));
        QFile::remove(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/limber/sessions.json");
    }

    void figureMovesBetweenStartAndHold_data() { exercises_data(); }
    void figureMovesBetweenStartAndHold() {
        QFETCH(QString, exercise);
        const QImage start = draw(exercise, 0), middle = draw(exercise, 0.5), hold = draw(exercise, 1);
        QVERIFY(start != middle);
        QVERIFY(middle != hold);
        // A roll goes all the way around, back to where it started.
        QCOMPARE(start == hold, exercise == "shoulder-rolls");
    }

    void figureDrawsTheOtherSide() {
        for (const Routine &routine : Catalog::routines()) {
            for (const Exercise &exercise : routine.exercises) {
                if (exercise.sides != 2)
                    continue;
                const QImage one = draw(exercise.id, 1),
                             other = draw(exercise.id, 1, Qt::white, Qt::black, false, true);
                QVERIFY2(one != other, qPrintable(exercise.id));
                QVERIFY2(pixels(other, Qt::red) > 300, qPrintable(exercise.id));
            }
        }
    }

    void exercisesAreComplete() {
        for (const Routine &routine : Catalog::routines()) {
            for (const Exercise &exercise : routine.exercises) {
                const QByteArray id = exercise.id.toUtf8();
                for (const QString &text : {exercise.name, exercise.cue, exercise.mistake, exercise.feel, exercise.source})
                    QVERIFY2(!text.isEmpty(), id);
                QVERIFY2(exercise.link.startsWith("https://"), id);
                QVERIFY2(exercise.move > 0 && exercise.repetitions > 0, id);
                QVERIFY2(exercise.sides == 1 || exercise.sides == 2, id);
                QVERIFY2(draw(exercise.id, 0) != draw("none", 0), id);
            }
        }
    }

    void routinesLastAboutThreeMinutes() {
        for (const Routine &routine : Catalog::routines())
            QVERIFY2(routine.seconds() >= 150 && routine.seconds() <= 210,
                     qPrintable(QString("%1: %2 s").arg(routine.id).arg(routine.seconds())));
    }

    void sessionRunsToTheEnd() {
        Backend backend(false);
        backend.start();
        const double length = Catalog::routines().first().seconds();
        for (double t = 0; t < length - 0.5; t += 0.25)
            backend.advance(0.25);
        QVERIFY(backend.active());
        backend.advance(0.6);
        QVERIFY(!backend.active());
        QVERIFY(backend.finished());
    }

    void sessionGivesFiveSecondsBeforeEachExercise() {
        Backend backend(false);
        backend.start();
        const QList<Exercise> exercises = Catalog::routines().first().exercises;
        for (const Exercise &exercise : exercises) {
            QCOMPARE(backend.exercise().value("id").toString(), exercise.id);
            QCOMPARE(backend.phase(), QString("ready"));
            QCOMPARE(backend.secondsLeft(), 5);
            backend.advance(4.9);
            QCOMPARE(backend.phase(), QString("ready"));
            backend.advance(0.2);
            QCOMPARE(backend.phase(), QString("move"));
            backend.advance(exercise.seconds() - 0.1);
        }
        QVERIFY(backend.finished());
    }

    void sessionPausesWithoutLosingTime() {
        Backend backend(false);
        backend.start();
        backend.advance(2.5);
        backend.togglePaused();
        backend.advance(60);
        QCOMPARE(backend.secondsLeft(), 3);
        backend.togglePaused();
        backend.advance(2.4);
        QCOMPARE(backend.phase(), QString("ready"));
        backend.advance(0.2);
        QCOMPARE(backend.phase(), QString("move"));
    }

    void sessionMovesBetweenExercises() {
        Backend backend(false);
        backend.start();
        backend.previous();
        QCOMPARE(backend.position(), 1);
        backend.next();
        QCOMPARE(backend.position(), 2);
        backend.advance(8);
        backend.previous();
        QCOMPARE(backend.position(), 1);
        QCOMPARE(backend.phase(), QString("ready"));
        for (int i = 0; i < 4; ++i)
            backend.next();
        QVERIFY(!backend.active());
        QVERIFY(backend.finished());

        backend.start();
        backend.stop();
        QVERIFY(!backend.active());
        QVERIFY(!backend.finished());
    }

    void sessionCountsSidesAndRepetitions() {
        Backend backend(false);
        backend.start();
        backend.next();
        QCOMPARE(backend.exercise().value("sides").toInt(), 2);
        backend.advance(5.5);
        QStringList seen;
        for (int i = 0; i < 6; ++i) {
            seen << QString("%1/%2").arg(backend.side()).arg(backend.repetition());
            backend.advance(14);
        }
        QCOMPARE(seen, QStringList({"1/1", "1/2", "1/3", "2/1", "2/2", "2/3"}));
    }

    void sessionFollowsTheClock() {
        Backend backend;
        backend.start();
        QTRY_COMPARE_WITH_TIMEOUT(backend.secondsLeft(), 4, 3000);
    }

    void holdAndReleaseSoundDifferent() {
        const QByteArray hold = Tones::samples("hold"), release = Tones::samples("release");
        QVERIFY(hold != release);
        for (const QByteArray &tone : {hold, release}) {
            const auto *sample = reinterpret_cast<const qint16 *>(tone.constData());
            const qsizetype count = tone.size() / 2;
            int loudest = 0;
            for (qsizetype i = 0; i < count; ++i)
                loudest = qMax(loudest, qAbs(int(sample[i])));
            // Audible, soft, and silent at both ends, so it never clicks.
            QVERIFY(loudest > 2000 && loudest < 16000);
            QVERIFY(qAbs(int(sample[0])) < 50 && qAbs(int(sample[count - 1])) < 50);
        }
    }

    void sessionSoundsHoldAndRelease() {
        QTemporaryDir dir;
        Backend backend(false, acceptedSettings(dir));
        QSignalSpy tones(&backend, &Backend::tone);
        auto heard = [&] {
            QStringList names;
            for (const auto &call : tones)
                names << call.first().toString();
            tones.clear();
            return names;
        };
        QSignalSpy started(&backend, &Backend::started);
        // Rolls never stop, so they sound once to begin and once to end.
        backend.start();
        QCOMPARE(started.count(), 1);
        backend.advance(5.1);
        QCOMPARE(heard(), QStringList{"hold"});
        backend.advance(15);
        QCOMPARE(heard(), QStringList{});
        backend.advance(15);
        QCOMPARE(backend.position(), 2);
        QCOMPARE(heard(), QStringList{"release"});

        backend.advance(5);
        QCOMPARE(heard(), QStringList{});
        backend.advance(2);
        QCOMPARE(heard(), QStringList{"hold"});
        backend.advance(10);
        QCOMPARE(heard(), QStringList{"release"});
    }

    void muteSilencesTheTonesAndIsRemembered() {
        QTemporaryDir dir;
        const QString settings = acceptedSettings(dir);
        {
            Backend backend(false, settings);
            QVERIFY(!backend.muted());
            backend.toggleMuted();
            QSignalSpy tones(&backend, &Backend::tone);
            backend.start();
            backend.advance(60);
            QCOMPARE(tones.count(), 0);
        }
        Backend again(false, settings);
        QVERIFY(again.muted());
        again.toggleMuted();
        QVERIFY(!Backend(false, settings).muted());
    }

    void logRecordsFinishedAndUnfinishedSessions() {
        QTemporaryDir dir;
        const QString log = dir.filePath("data/sessions.json"), settings = acceptedSettings(dir);
        auto entries = [&] {
            QFile file(log);
            return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).array() : QJsonArray();
        };
        {
            Backend backend(false, settings, log);
            QVERIFY(entries().isEmpty());
            backend.start();
            backend.advance(300);
            QCOMPARE(entries().size(), 1);
            QCOMPARE(entries().at(0)["routine"].toString(), QString("neck"));
            QVERIFY(entries().at(0)["finished"].toBool());
            const QDateTime started = QDateTime::fromString(entries().at(0)["started"].toString(), Qt::ISODateWithMs);
            QVERIFY(qAbs(started.secsTo(QDateTime::currentDateTimeUtc())) < 60);

            backend.select(2);
            backend.start();
            backend.advance(10);
            backend.stop();
            QCOMPARE(entries().size(), 2);
            QCOMPARE(entries().at(1)["routine"].toString(), QString("back"));
            QVERIFY(!entries().at(1)["finished"].toBool(true));
            backend.start();
        }
        // Quitting in the middle of one ends it early too.
        QCOMPARE(entries().size(), 3);
        QVERIFY(!entries().at(2)["finished"].toBool(true));
    }

    void leastRecentlyFinishedRoutineIsPreselected() {
        QTemporaryDir dir;
        const QString log = dir.filePath("sessions.json"), settings = acceptedSettings(dir);
        auto preselected = [&] { return Backend(false, settings, log).selected(); };
        const QDateTime monday(QDate(2026, 1, 5), QTime(9, 0));
        QCOMPARE(preselected(), 0);
        SessionLog(log).record("neck", monday, true);
        QCOMPARE(preselected(), 1);
        // One ended early doesn't count.
        SessionLog(log).record("wrists", monday.addDays(1), false);
        QCOMPARE(preselected(), 1);
        SessionLog(log).record("desk", monday.addDays(1), true);
        SessionLog(log).record("wrists", monday.addDays(2), true);
        SessionLog(log).record("back", monday.addDays(3), true);
        QCOMPARE(preselected(), 0);
        SessionLog(log).record("neck", monday.addDays(4), true);
        QCOMPARE(preselected(), 3);

        // Finishing it moves on to the next, without opening Limber again.
        Backend backend(false, settings, log);
        backend.start();
        backend.advance(300);
        QCOMPARE(backend.selected(), 1);
    }

    void weekCountsFinishedSessions() {
        QTemporaryDir dir;
        SessionLog log(dir.filePath("sessions.json"));
        const QDate wednesday(2027, 1, 6);
        QCOMPARE(log.finishedInWeekOf(wednesday, Qt::Monday), 0);
        log.record("neck", QDateTime(QDate(2027, 1, 2), QTime(23, 59)), true);
        log.record("neck", QDateTime(QDate(2027, 1, 3), QTime(0, 0)), true);
        log.record("neck", QDateTime(QDate(2027, 1, 4), QTime(0, 0)), true);
        log.record("back", QDateTime(wednesday, QTime(12, 0)), true);
        log.record("back", QDateTime(wednesday, QTime(13, 0)), false);
        QCOMPARE(log.finishedInWeekOf(wednesday, Qt::Monday), 2);
        QCOMPARE(log.finishedInWeekOf(wednesday, Qt::Sunday), 3);
        // On the first day itself, the week has just begun.
        QCOMPARE(log.finishedInWeekOf(QDate(2027, 1, 4), Qt::Monday), 2);
        QCOMPARE(log.finishedInWeekOf(QDate(2027, 1, 11), Qt::Monday), 0);
    }

    void damagedLogIsReportedAndKept_data() {
        QTest::addColumn<QByteArray>("contents");
        QTest::newRow("cut off") << QByteArray("[{\"routine\": \"ne");
        QTest::newRow("empty") << QByteArray();
        QTest::newRow("not a list") << QByteArray("{}");
        QTest::newRow("bad entry") << QByteArray("[{\"routine\": \"neck\", \"started\": \"soon\", \"finished\": true}]");
    }
    void damagedLogIsReportedAndKept() {
        QFETCH(QByteArray, contents);
        QTemporaryDir dir;
        const QString log = dir.filePath("sessions.json"), settings = acceptedSettings(dir);
        auto read = [&](const QString &name) {
            QFile file(dir.filePath(name));
            return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("missing");
        };
        QVERIFY(write(dir.filePath("sessions-damaged.json"), "an earlier one"));
        QVERIFY(write(log, contents));
        Backend backend(false, settings, log);
        QVERIFY(backend.logProblem().contains("sessions-damaged-2.json"));
        QCOMPARE(read("sessions-damaged-2.json"), contents);
        QCOMPARE(read("sessions-damaged.json"), QByteArray("an earlier one"));

        // Sessions are recorded again, and the message stays until Limber closes.
        backend.start();
        backend.advance(300);
        QCOMPARE(backend.finishedThisWeek(), 1);
        QVERIFY(!backend.logProblem().isEmpty());
        QVERIFY(Backend(false, settings, log).logProblem().isEmpty());
    }

    void logThatCannotBeSavedIsReported() {
        QTemporaryDir dir;
        QVERIFY(write(dir.filePath("file"), "not a folder"));
        Backend backend(false, acceptedSettings(dir), dir.filePath("file/sessions.json"));
        QVERIFY(backend.logProblem().isEmpty());
        backend.start();
        backend.advance(300);
        QVERIFY(backend.finished());
        QVERIFY(backend.logProblem().contains("couldn't be saved"));
    }

    void logThatCannotBeReadIsLeftAlone() {
        // A folder in its place can't be opened, even by root as in CI.
        QTemporaryDir dir;
        const QString log = dir.filePath("sessions.json");
        QVERIFY(QDir().mkpath(log + "/inside"));
        Backend backend(false, acceptedSettings(dir), log);
        QVERIFY(backend.logProblem().contains("can't be read"));
        backend.start();
        backend.advance(300);
        QVERIFY(backend.logProblem().contains("can't be read"));
        QVERIFY(QFileInfo(log + "/inside").isDir());
    }

    void noSessionStartsBeforeTheSafetyNoteIsAccepted() {
        QTemporaryDir dir;
        const QString settings = dir.filePath("settings.ini"), log = dir.filePath("sessions.json");
        {
            Backend backend(false, settings, log);
            QVERIFY(!backend.safetyAccepted());
            backend.start();
            QVERIFY(!backend.active());
        }
        Backend backend(false, settings, log);
        QVERIFY(!backend.safetyAccepted());
        backend.acceptSafety();
        backend.start();
        QVERIFY(backend.active());
        QVERIFY(Backend(false, settings, log).safetyAccepted());
    }

    void startCommandStartsTheRoutine_data() {
        QTest::addColumn<QString>("routine");
        for (const Routine &routine : Catalog::routines())
            QTest::newRow(qPrintable(routine.id)) << routine.id;
    }
    void startCommandStartsTheRoutine() {
        QFETCH(QString, routine);
        QTemporaryDir home;
        QVERIFY(QDir().mkpath(home.filePath("config/limber")));
        QVERIFY(write(home.filePath("config/limber/settings.ini"), "[General]\nsafetyAccepted=true\n"));
        const Run run = runLimber({"start", routine}, home.path(), true);
        QVERIFY2(run.code == 0, qPrintable(run.err));
        QVERIFY(QFile::exists(home.filePath("window.png")));
        QCOMPARE(startedRoutines(home.path()), QStringList{routine});
    }

    void startCommandWaitsForTheSafetyNote() {
        QTemporaryDir home;
        QCOMPARE(runLimber({"start", "back"}, home.path(), true).code, 0);
        QCOMPARE(startedRoutines(home.path()), QStringList());
        QCOMPARE(runLimber({"start", "back"}, home.path(), true, "Space").code, 0);
        QCOMPARE(startedRoutines(home.path()), QStringList{"back"});
    }

    void acceptingTheSafetyNoteAloneStartsNothing() {
        QTemporaryDir home;
        QCOMPARE(runLimber({}, home.path(), true, "Space").code, 0);
        QCOMPARE(startedRoutines(home.path()), QStringList());
    }

    void wrongCommandsFailWithoutAWindow_data() {
        QTest::addColumn<QStringList>("arguments");
        QTest::addColumn<QString>("message");
        QTest::addColumn<bool>("namesRoutines");
        QTest::newRow("unknown routine") << QStringList{"start", "knees"} << "Unknown routine: knees" << true;
        QTest::newRow("no routine") << QStringList{"start"} << "Say which routine to start." << true;
        QTest::newRow("unknown command") << QStringList{"stretch"} << "Unknown argument: stretch" << false;
        QTest::newRow("too much") << QStringList{"start", "neck", "back"} << "Unknown argument: back" << false;
    }
    void wrongCommandsFailWithoutAWindow() {
        QFETCH(QStringList, arguments);
        QFETCH(QString, message);
        QFETCH(bool, namesRoutines);
        QTemporaryDir home;
        const Run run = runLimber(arguments, home.path());
        QCOMPARE(run.code, 1);
        QVERIFY(run.out.isEmpty());
        QVERIFY2(run.err.contains(message), qPrintable(run.err));
        for (const Routine &routine : Catalog::routines())
            QCOMPARE(run.err.contains("  " + routine.id + " "), namesRoutines);
    }

    void helpAndVersionNeedNoDisplay() {
        QTemporaryDir home;
        const Run help = runLimber({"--help"}, home.path());
        QCOMPARE(help.code, 0);
        for (const Routine &routine : Catalog::routines())
            QVERIFY2(help.out.contains("  " + routine.id + " "), qPrintable(help.out));
        const Run version = runLimber({"--version"}, home.path());
        QCOMPARE(version.code, 0);
        QVERIFY2(version.out.startsWith("limber 0."), qPrintable(version.out));
    }

    void sourcesCoverEveryExercise() {
        QMap<QString, QString> covered;
        for (const QVariant &entry : Backend(false).sources()) {
            const QVariantMap source = entry.toMap();
            const QString link = source.value("link").toString();
            QVERIFY2(!covered.contains(link), qPrintable(link));
            QVERIFY2(link.startsWith("https://") && !source.value("title").toString().isEmpty(), qPrintable(link));
            covered[link] = source.value("exercises").toString();
        }
        for (const Routine &routine : Catalog::routines()) {
            for (const Exercise &exercise : routine.exercises) {
                QVERIFY2(covered.value(exercise.link).contains(exercise.name), qPrintable(exercise.id));
                for (const Source &other : exercise.others)
                    QVERIFY2(covered.value(other.link).contains(exercise.name), qPrintable(exercise.id));
                if (routine.id == "desk")
                    QVERIFY2(!exercise.others.isEmpty(), qPrintable(exercise.id));
            }
        }
    }

    void readmeListsEverySource() {
        QFile readme(QFINDTESTDATA("../README.md"));
        QVERIFY(readme.open(QIODevice::ReadOnly));
        const QString text = QString::fromUtf8(readme.readAll());
        for (const QVariant &source : Backend(false).sources()) {
            const QString link = source.toMap().value("link").toString();
            QVERIFY2(text.contains("](" + link + ")"), qPrintable(link));
        }
    }

    void unknownRoutinesCannotBeChosen() {
        Backend backend(false);
        backend.select(7);
        QCOMPARE(backend.selected(), 0);
        backend.select(-1);
        QCOMPARE(backend.selected(), 0);
    }

    void backExercisesAlternateSides() {
        const QList<Exercise> exercises = Catalog::routines().at(2).exercises;
        QCOMPARE(exercises.size(), 3);
        Backend backend(false);
        backend.select(2);
        backend.start();
        for (const Exercise &exercise : exercises) {
            backend.advance(5.5);
            QStringList seen;
            for (int i = 0; i < 4; ++i) {
                seen << QString("%1/%2").arg(backend.side()).arg(backend.repetition());
                backend.advance(2 * exercise.move + exercise.hold);
            }
            QCOMPARE(seen, QStringList({"1/1", "2/1", "1/2", "2/2"}));
            backend.next();
        }
    }

    void backExercisesCarryTheChairWarning() {
        const QList<Exercise> exercises = Catalog::routines().at(2).exercises;
        for (const Exercise &exercise : exercises)
            QVERIFY2(exercise.warning.startsWith("Sit on a stable chair"), qPrintable(exercise.id));
    }

    void deskResetHasItsFiveExercises() {
        const Routine desk = Catalog::routines().at(3);
        QCOMPARE(desk.id, QString("desk"));
        QStringList ids, warned;
        for (const Exercise &exercise : desk.exercises) {
            ids << exercise.id;
            if (!exercise.warning.isEmpty())
                warned << exercise.id;
        }
        QCOMPARE(ids, QStringList({"neck-turn", "arm-across", "overhead-reach", "finger-spread", "ankle-points"}));
        // Only the one that lifts a foot needs a steady chair.
        QCOMPARE(warned, QStringList{"ankle-points"});
        QVERIFY(desk.exercises.last().warning.startsWith("Sit on a stable chair"));
    }

    void figureFollowsTheTheme_data() { exercises_data(); }
    void figureFollowsTheTheme() {
        QFETCH(QString, exercise);
        QVERIFY(draw(exercise, 0) != draw(exercise, 0, Qt::black, Qt::white));
    }

    void figureHighlightsTheWorkingArea_data() { exercises_data(); }
    void figureHighlightsTheWorkingArea() {
        QFETCH(QString, exercise);
        for (const qreal progress : {0.0, 0.5, 1.0})
            QVERIFY(pixels(draw(exercise, progress), Qt::red) > 300);
    }

    void figureShowsAnArrow_data() { exercises_data(); }
    void figureShowsAnArrow() {
        QFETCH(QString, exercise);
        QVERIFY(pixels(draw(exercise, 1, Qt::white, Qt::black, true), Qt::red)
                > pixels(draw(exercise, 1), Qt::red) + 50);
    }

    void themeFallsBack() {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QColor("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QColor("black"));
        QVERIFY(!theme.light());
        QCOMPARE(theme.radius(), 0);
    }

    void themeReadsThePalette() {
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath("theme"));
        QVERIFY(write(dir.path() + "/theme/colors.toml", "mode = \"light\"\n"
                                                         "theme_type = \"dark\"\n"
                                                         "accent = \"#112233\"\n"
                                                         "bg = #fafafa # paper\n"
                                                         "foreground = '#202020'\n"
                                                         "color1 = \"#aa0000\"\n"));

        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QColor("#112233"));
        QCOMPARE(theme.accentForeground(), QColor("white"));
        QCOMPARE(theme.background(), QColor("#fafafa"));
        QCOMPARE(theme.foreground(), QColor("#202020"));
        QCOMPARE(theme.colors().value("red").value<QColor>(), QColor("#aa0000"));
        QVERIFY(theme.light());
    }

    void themeAsksHyprlandAgainOnlyWhenItReloads() {
        // The fake Hyprland lives outside the theme directory, whose changes
        // the Theme also follows.
        QTemporaryDir dir, hypr;
        const QString command = fakeHyprctl(hypr.path());
        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":4}"));
        QLocalServer events;
        QVERIFY(events.listen(hypr.filePath("events.sock")));

        // Once on start, and once more when the event socket connects.
        Theme theme(dir.path(), nullptr, command, events.fullServerName());
        QTRY_VERIFY(events.hasPendingConnections());
        QLocalSocket *hyprland = events.nextPendingConnection();
        QTRY_COMPARE(lines(hypr.filePath("calls")), 2);
        QTRY_COMPARE(theme.radius(), 4);

        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":10}"));
        QTest::qWait(300);
        QCOMPARE(lines(hypr.filePath("calls")), 2);
        // Events arrive in pieces; only a whole configreloaded line counts.
        hyprland->write("activewindow>>kitty,~\nconfigrel");
        hyprland->flush();
        QTest::qWait(100);
        QCOMPARE(lines(hypr.filePath("calls")), 2);
        hyprland->write("oaded>>\n");
        QTRY_COMPARE(theme.radius(), 10);
        QCOMPARE(lines(hypr.filePath("calls")), 3);
    }

    void themeReachesHyprlandOnceItListens() {
        QTemporaryDir dir, hypr;
        const QString command = fakeHyprctl(hypr.path());
        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":4}"));
        Theme theme(dir.path(), nullptr, command, hypr.filePath("events.sock"));
        QTRY_COMPARE(theme.radius(), 4);

        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":8}"));
        QLocalServer events;
        QVERIFY(events.listen(hypr.filePath("events.sock")));
        QTRY_VERIFY_WITH_TIMEOUT(events.hasPendingConnections(), 5000);
        QTRY_COMPARE(theme.radius(), 8);
    }

    void translatorFallsBackToEnglish() {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Save").isNull());
    }

    void translatorFollowsTheLanguageFile() {
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/language", "pt-BR\n"));
        QVERIFY(write(dir.path() + "/pt.json", R"({"Save": "Guardar", "Open": "Abrir"})"));
        QVERIFY(write(dir.path() + "/pt-BR.json", R"({"Save": "Salvar"})"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QCOMPARE(translator.translate("Main", "Save"), QString("Salvar"));
        QCOMPARE(translator.translate("Main", "Open"), QString("Abrir"));
        QVERIFY(translator.translate("Main", "Quit").isNull());
    }

    void translatorSeesAFirstPick() {
        // Before the first pick there is no ~/.config/omarchy to watch.
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/da.json", R"({"Save": "Gem"})"));
        Translator translator(dir.path() + "/omarchy/language", dir.path());
        QVERIFY(QDir(dir.path()).mkpath("omarchy"));
        QVERIFY(write(dir.path() + "/omarchy/language", "da\n"));
        QTRY_COMPARE(translator.translate("Main", "Save"), QString("Gem"));
    }

    void translatorPicksPluralForms() {
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/language", "ru\n"));
        QVERIFY(write(dir.path() + "/en.json", R"({"%n clips": {"one": "%n clip", "other": "%n clips"},
                                                   "%n files": {"one": "%n file", "other": "%n files"}})"));
        QVERIFY(write(dir.path() + "/ru.json", R"({"%n clips": {"one": "%n клип", "few": "%n клипа", "many": "%n клипов", "other": "%n клипа"}})"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 21), QString("%n клип"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 22), QString("%n клипа"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 25), QString("%n клипов"));
        // An untranslated counted string falls back to English, with English rules.
        QCOMPARE(translator.translate("Main", "%n files", nullptr, 21), QString("%n files"));
    }

    void englishCatalogListsEveryString() {
        // en.json is what translators work from: every text the sources
        // translate is in it, as itself or, when counted, as its English
        // plural forms, and nothing else is.
        const QString sources = QFileInfo(QFINDTESTDATA("../src/Main.qml")).absolutePath();
        QStringList problems;
        const QMap<QString, bool> used = translatables(sources, &problems);
        const QJsonObject english = readCatalog(sources + "/i18n/en.json");
        for (auto it = used.begin(); it != used.end(); ++it) {
            const QJsonValue value = english.value(it.key());
            if (value.isUndefined())
                problems << "missing from en.json: " + it.key();
            else if (it.value() && (value.toObject().keys() != QStringList{"one", "other"}
                                    || value.toObject().value("other").toString() != it.key()))
                problems << "counted, so needs its one and other forms: " + it.key();
            else if (!it.value() && value.toString() != it.key())
                problems << "should be itself: " + it.key();
        }
        for (const QString &key : english.keys())
            if (!used.contains(key))
                problems << "in en.json but no source translates it: " + key;
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
    }

    void catalogsMatchTheEnglishOne() {
        // A catalog may lack a string (it shows in English meanwhile), but what
        // it has translates something in en.json, with the same placeholders,
        // and a counted string has every form its language uses.
        const QString folder = QFileInfo(QFINDTESTDATA("../src/i18n/en.json")).absolutePath();
        const QJsonObject english = readCatalog(folder + "/en.json");
        QStringList problems;
        for (const QFileInfo &file : QDir(folder).entryInfoList({"*.json"}, QDir::Files)) {
            const QString code = file.completeBaseName();
            const QJsonObject catalog = readCatalog(file.filePath());
            if (catalog.isEmpty())
                problems << code + ": not a JSON object, or empty";
            // Some languages reach a form only at a million ("many" in French).
            QSet<QString> categories{"other", Translator::pluralCategory(code, 1000000)};
            for (long long n = 0; n <= 1000; ++n)
                categories << Translator::pluralCategory(code, n);
            for (auto it = catalog.begin(); it != catalog.end(); ++it) {
                const QString where = code + ": " + it.key() + ": ";
                const QJsonValue source = english.value(it.key());
                if (source.isUndefined()) {
                    problems << where + "not in en.json";
                } else if (source.isString()) {
                    if (!it.value().isString() || it.value().toString().isEmpty())
                        problems << where + "needs a translation";
                    else if (placeholders(it.value().toString()) != placeholders(it.key()))
                        problems << where + "has other placeholders than the English";
                } else {
                    const QJsonObject forms = it.value().toObject();
                    const QStringList wanted = placeholders(source.toObject().value("other").toString());
                    for (const QString &category : categories)
                        if (forms.value(category).toString().isEmpty())
                            problems << where + "needs its " + category + " form";
                    // A form other than "other" may say its number in words.
                    for (auto form = forms.begin(); form != forms.end(); ++form) {
                        const QStringList has = placeholders(form.value().toString());
                        QStringList needed = wanted;
                        if (form.key() != "other")
                            needed.removeIf([&](const QString &p) { return p.endsWith('n') && !has.contains(p); });
                        if (has != needed)
                            problems << where + form.key() + " has other placeholders than the English";
                    }
                }
            }
        }
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
    }

    void windowLoadsAndAnswersTheKeyboard() {
        // A temp language and theme, so the test never depends on the desktop's.
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language");
        QCoreApplication::installTranslator(&translator);
        Theme theme(dir.path());
        Backend backend(false, dir.filePath("settings.ini"), dir.filePath("sessions.json"));
        Tones tones;

        QQmlApplicationEngine engine;
        QStringList warnings;
        connect(&engine, &QQmlEngine::warnings, this, [&](const QList<QQmlError> &errors) {
            for (const auto &error : errors)
                warnings << error.toString();
        });
        engine.rootContext()->setContextProperty("translator", &translator);
        engine.rootContext()->setContextProperty("theme", &theme);
        engine.rootContext()->setContextProperty("backend", &backend);
        engine.rootContext()->setContextProperty("tones", &tones);
        engine.load(QUrl("qrc:/Main.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));

        QQuickItem *root = window->contentItem();
        auto text = [&](const QString &name) { return item(root, name)->property("text").toString(); };
        auto shown = [&](const QString &name) { return item(root, name)->isVisible(); };

        // The safety note comes first, and Space accepts it without starting.
        QVERIFY(shown("safety") && !shown("home") && !shown("session"));
        QTest::keyClick(window, Qt::Key_Space);
        QVERIFY(!shown("safety") && !backend.active());

        // Home lists the routines with their length.
        QVERIFY(shown("home") && !shown("session"));
        QCOMPARE(item(item(root, "routine0"), "length")->property("text").toString(), QString("3 min"));
        QCOMPARE(item(item(root, "routine1"), "length")->property("text").toString(), QString("3 min"));
        QCOMPARE(item(item(root, "routine2"), "length")->property("text").toString(), QString("3 min"));
        QCOMPARE(item(item(root, "routine3"), "length")->property("text").toString(), QString("3 min"));

        QVERIFY(!shown("week") && !shown("logProblem"));

        // Space starts, and the gap shows both pictures and the cue.
        QTest::keyClick(window, Qt::Key_Space);
        QVERIFY(shown("session") && !shown("home"));
        QCOMPARE(text("status"), QString("Get ready: 5"));
        QCOMPARE(text("cue"), Catalog::routines().first().exercises.first().cue);
        QVERIFY(shown("start") && shown("hold") && !shown("moving"));

        QTest::keyClick(window, Qt::Key_Space);
        QCOMPARE(text("status"), QString("Paused"));
        QTest::keyClick(window, Qt::Key_Space);

        QTest::keyClick(window, Qt::Key_M);
        QCOMPARE(text("position"), QString("1 of 4 · Muted"));
        QTest::keyClick(window, Qt::Key_M);
        QCOMPARE(text("position"), QString("1 of 4"));

        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(text("name"), QString("Side neck stretch"));
        QTest::keyClick(window, Qt::Key_Left);
        QCOMPARE(text("name"), QString("Shoulder rolls"));
        QTest::keyClick(window, Qt::Key_Right);

        // The figure moves into the hold, which counts down.
        backend.advance(6);
        QVERIFY(shown("moving") && !shown("hold"));
        QVERIFY(item(root, "moving")->property("progress").toReal() > 0.1);
        backend.advance(1.5);
        QCOMPARE(text("status"), QString("Hold: 10"));
        QCOMPARE(item(root, "moving")->property("progress").toReal(), 1.0);
        QCOMPARE(text("counts"), QString("First side · Repetition 1 of 3"));
        backend.advance(3 * 14);
        QCOMPARE(text("counts"), QString("Other side · Repetition 1 of 3"));
        QVERIFY(item(root, "moving")->property("mirrored").toBool());

        // Still pictures instead of movement.
        QTest::keyClick(window, Qt::Key_A);
        QVERIFY(shown("start") && shown("hold") && !shown("moving"));
        QCOMPARE(item(root, "start")->property("progress").toReal(), 0.0);
        QCOMPARE(item(root, "hold")->property("progress").toReal(), 1.0);
        QVERIFY(item(root, "hold")->property("guides").toBool());

        QTest::keyClick(window, Qt::Key_Escape);
        QVERIFY(shown("home") && !shown("session"));

        // 2 chooses Wrists.
        QTest::keyClick(window, Qt::Key_2);
        QCOMPARE(backend.selected(), 1);
        QTest::keyClick(window, Qt::Key_Space);
        QCOMPARE(text("name"), QString("Palm-up wrist stretch"));
        QCOMPARE(text("position"), QString("1 of 3"));
        QTest::keyClick(window, Qt::Key_Escape);

        // 3 chooses Back, whose chair warning shows only in the gap.
        QTest::keyClick(window, Qt::Key_3);
        QCOMPARE(backend.selected(), 2);
        QTest::keyClick(window, Qt::Key_Space);
        QCOMPARE(text("name"), QString("Upper-body twist"));
        QVERIFY(shown("warning") && text("warning").contains("If it has wheels"));
        backend.advance(6);
        QVERIFY(!shown("warning"));
        QTest::keyClick(window, Qt::Key_Escape);

        // 4 chooses Desk reset.
        QTest::keyClick(window, Qt::Key_4);
        QCOMPARE(backend.selected(), 3);
        QTest::keyClick(window, Qt::Key_Space);
        QCOMPARE(text("name"), QString("Neck turn"));
        QCOMPARE(text("position"), QString("1 of 5"));
        QTest::keyClick(window, Qt::Key_Escape);

        // The week's line appears with the first finished session.
        QVERIFY(!shown("week"));
        for (const QString line : {"1 session finished this week", "2 sessions finished this week"}) {
            QTest::keyClick(window, Qt::Key_Space);
            backend.advance(300);
            QVERIFY(shown("week"));
            QCOMPARE(text("week"), line);
        }

        // Help holds a running session, and ? closes it again.
        auto *help = window->findChild<QObject *>("help");
        QTest::keyClick(window, Qt::Key_Space);
        QTest::keyClick(window, '?');
        QTRY_VERIFY(help->property("opened").toBool());
        QVERIFY(backend.paused());
        auto *scroll = help->property("contentItem").value<QQuickItem *>();
        QVERIFY(item(scroll, "helpSafety")->property("text").toString().contains("No clinician has reviewed it"));
        for (int i = 0; i < backend.sources().size(); ++i)
            QVERIFY(item(scroll, "source" + QString::number(i)));

        // It scrolls with the arrows, and Tab brings a source into view.
        window->resize(640, 460);
        QTRY_VERIFY(scroll->height() < 460);
        QTest::keyClick(window, Qt::Key_Down);
        QVERIFY(scroll->property("contentY").toReal() > 0);
        QTest::keyClick(window, Qt::Key_Up);
        QCOMPARE(scroll->property("contentY").toReal(), 0.0);
        QTest::keyClick(window, Qt::Key_Tab);
        auto *source = item(scroll, "source0");
        QVERIFY(source->hasActiveFocus());
        QVERIFY(source->y() + source->height() <= scroll->property("contentY").toReal() + scroll->height() + 1);

        QTest::keyClick(window, '?');
        // A Material popup animates out: `opened` drops at once, `visible` after.
        QTRY_VERIFY(!help->property("visible").toBool());
        QVERIFY(backend.active() && !backend.paused());

        // Escape closes the help first, not the session behind it.
        QTest::keyClick(window, '?');
        QTRY_VERIFY(help->property("opened").toBool());
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!help->property("visible").toBool());
        QVERIFY(backend.active());

        QVERIFY2(warnings.isEmpty(), qPrintable(warnings.join('\n')));
        QCoreApplication::removeTranslator(&translator);
    }
};

QTEST_MAIN(LimberTests)
#include "limber_tests.moc"
