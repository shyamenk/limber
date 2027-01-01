import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import Limber

ApplicationWindow {
    id: win
    width: 960
    height: 680
    minimumWidth: 640
    minimumHeight: 460
    visible: true
    title: "Limber"
    color: theme.background

    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    readonly property bool rightToLeft: Qt.application.layoutDirection === Qt.RightToLeft

    Shortcut { sequence: "?"; onActivated: help.opened ? help.close() : help.open() }
    Shortcut { sequence: "Q"; onActivated: Qt.quit() }
    Shortcut { sequence: "Space"; onActivated: backend.active ? backend.togglePaused() : backend.start() }
    Shortcut { sequence: "A"; onActivated: backend.toggleAnimated() }
    Shortcut { sequence: "M"; onActivated: backend.toggleMuted() }
    Shortcut { sequence: "1"; onActivated: backend.select(0) }
    Shortcut { sequence: "2"; onActivated: backend.select(1) }
    Shortcut { sequence: "3"; onActivated: backend.select(2) }
    Shortcut { sequence: "4"; onActivated: backend.select(3) }
    Shortcut { sequence: "Left"; enabled: backend.active; onActivated: backend.previous() }
    Shortcut { sequence: "Right"; enabled: backend.active; onActivated: backend.next() }
    Shortcut { sequence: "Escape"; enabled: backend.active; onActivated: backend.stop() }

    component Pose: Figure {
        exercise: backend.exercise.id ?? ""
        mirrored: backend.side === 2
        foreground: theme.foreground
        background: theme.background
        accent: theme.accent
    }

    component Caption: Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
    }

    // Right-to-left languages mirror the window; the Translator sets the
    // application's layout direction.
    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: win.rightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            objectName: "home"
            anchors.centerIn: parent
            width: Math.min(parent.width - 64, 480)
            visible: !backend.active
            spacing: 12

            Caption { text: qsTr("Take a movement break"); font.pixelSize: 28 }
            Caption {
                objectName: "finished"
                text: backend.finished ? qsTr("Session finished.") : qsTr("All exercises are done sitting down.")
                bottomPadding: 12
            }

            Repeater {
                model: backend.routines
                delegate: Rectangle {
                    id: routine
                    required property int index
                    required property var modelData
                    readonly property bool current: index === backend.selected
                    objectName: "routine" + index
                    Layout.fillWidth: true
                    implicitHeight: 56
                    radius: theme.radius
                    color: current ? theme.accent : "transparent"
                    border.color: current ? theme.accent : theme.colors.selection ?? theme.foreground

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 16
                        anchors.rightMargin: 16
                        spacing: 16

                        Label {
                            text: routine.index + 1
                            font.bold: true
                            color: routine.current ? theme.accentForeground : theme.accent
                        }
                        Label {
                            Layout.fillWidth: true
                            text: routine.modelData.name
                            font.pixelSize: 18
                            elide: Text.ElideRight
                            color: routine.current ? theme.accentForeground : theme.foreground
                        }
                        Label {
                            objectName: "length"
                            text: qsTr("%1 min").arg(routine.modelData.minutes)
                            color: routine.current ? theme.accentForeground : theme.foreground
                        }
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: backend.select(routine.index)
                        onDoubleClicked: backend.start()
                    }
                }
            }

            Caption { text: qsTr("Press Space to start, or ? for help"); topPadding: 12 }
            Caption {
                objectName: "week"
                // The smallest window has room for one line or the other.
                visible: backend.finishedThisWeek > 0 && backend.logProblem === ""
                text: qsTr("%Ln sessions finished this week", "", backend.finishedThisWeek)
            }
            Caption {
                objectName: "logProblem"
                visible: text !== ""
                text: backend.logProblem
                font.bold: true
            }
        }

        ColumnLayout {
            id: session
            objectName: "session"
            anchors.fill: parent
            anchors.margins: 32
            visible: backend.active
            spacing: 8

            readonly property bool ready: backend.phase === "ready"

            Caption {
                objectName: "position"
                text: {
                    const position = qsTr("%1 of %2").arg(backend.position).arg(backend.exercise.count ?? 0)
                    if (backend.muted)
                        return position + " · " + qsTr("Muted")
                    return tones.silent ? position + " · " + qsTr("No sound device found") : position
                }
            }
            Caption { objectName: "name"; text: backend.exercise.name ?? ""; font.pixelSize: 28 }

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                Pose {
                    objectName: "moving"
                    anchors.fill: parent
                    visible: backend.animated && !session.ready
                    progress: backend.progress
                }

                // The gap shows both pictures, whether or not animation is on.
                RowLayout {
                    anchors.fill: parent
                    visible: !backend.animated || session.ready
                    spacing: 24

                    ColumnLayout {
                        Layout.preferredWidth: 1
                        Pose {
                            objectName: "start"
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            guides: false
                        }
                        Caption { text: qsTr("Start") }
                    }
                    ColumnLayout {
                        Layout.preferredWidth: 1
                        Pose {
                            objectName: "hold"
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            progress: backend.exercise.circular ? 0.33 : 1
                        }
                        Caption { text: backend.exercise.circular ? qsTr("Move") : qsTr("Hold") }
                    }
                }
            }

            Caption {
                objectName: "status"
                font.pixelSize: 24
                font.bold: true
                color: theme.accent
                text: backend.paused ? qsTr("Paused")
                    : session.ready ? qsTr("Get ready: %1").arg(backend.secondsLeft)
                    : backend.exercise.circular ? qsTr("Keep rolling")
                    : backend.phase === "hold" ? qsTr("Hold: %1").arg(backend.secondsLeft)
                    : backend.phase === "move" ? qsTr("Move slowly")
                    : qsTr("Release slowly")
            }
            Caption {
                objectName: "counts"
                text: {
                    const repetition = qsTr("Repetition %1 of %2").arg(backend.repetition).arg(backend.exercise.repetitions ?? 1)
                    if (backend.exercise.sides !== 2)
                        return repetition
                    return (backend.side === 1 ? qsTr("First side") : qsTr("Other side")) + " · " + repetition
                }
            }
            Caption { objectName: "cue"; text: backend.exercise.cue ?? ""; font.pixelSize: 18 }
            Caption { text: backend.exercise.mistake ?? "" }
            Caption { text: backend.exercise.feel ?? "" }
            Caption {
                objectName: "warning"
                visible: session.ready && text !== ""
                text: backend.exercise.warning ?? ""
                font.bold: true
            }
        }
    }

    Popup {
        id: help
        objectName: "help"
        anchors.centerIn: Overlay.overlay
        modal: true
        focus: true
        padding: 24
        background: Rectangle {
            color: theme.background
            border.color: theme.colors.selection
            radius: theme.radius
        }

        ColumnLayout {
            spacing: 8
            // A popup is not an Item and doesn't inherit the window's
            // mirroring, so its content opts in.
            LayoutMirroring.enabled: win.rightToLeft
            LayoutMirroring.childrenInherit: true

            Repeater {
                model: [
                    { keys: "Space", action: qsTr("Start, pause or resume") },
                    { keys: "1 2 3 4", action: qsTr("Choose a routine") },
                    { keys: "← →", action: qsTr("Previous or next exercise") },
                    { keys: "Esc", action: qsTr("End the session") },
                    { keys: "M", action: qsTr("Mute or unmute the tones") },
                    { keys: "A", action: qsTr("Switch between animation and still pictures") },
                    { keys: "?", action: qsTr("Show or hide the shortcuts") },
                    { keys: "Q", action: qsTr("Quit") }
                ]
                delegate: RowLayout {
                    required property var modelData
                    spacing: 24

                    Label {
                        Layout.preferredWidth: 64
                        text: modelData.keys
                        color: theme.accent
                        font.bold: true
                    }
                    Label { text: modelData.action }
                }
            }
        }
    }
}
