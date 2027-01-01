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

    Shortcut { sequence: "?"; enabled: !help.visible; onActivated: help.open() }
    Shortcut { sequence: "Q"; enabled: !help.visible; onActivated: Qt.quit() }
    Shortcut { sequence: "Space"; onActivated: !backend.safetyAccepted ? backend.acceptSafety() : backend.active ? backend.togglePaused() : backend.start() }
    Shortcut { sequence: "A"; onActivated: backend.toggleAnimated() }
    Shortcut { sequence: "M"; onActivated: backend.toggleMuted() }
    Shortcut { sequence: "1"; onActivated: backend.select(0) }
    Shortcut { sequence: "2"; onActivated: backend.select(1) }
    Shortcut { sequence: "3"; onActivated: backend.select(2) }
    Shortcut { sequence: "4"; onActivated: backend.select(3) }
    Shortcut { sequence: "Left"; enabled: backend.active; onActivated: backend.previous() }
    Shortcut { sequence: "Right"; enabled: backend.active; onActivated: backend.next() }
    Shortcut { sequence: "Escape"; enabled: backend.active; onActivated: backend.stop() }

    readonly property string safetyNote: qsTr("Limber offers general movement breaks, not medical advice. No clinician has reviewed it. Move gently, and stop if you feel pain, dizziness, numbness or tingling. If you have an injury, a medical condition or recent surgery, ask a health professional first.")
    readonly property string chairNote: qsTr("Sit on a stable chair with both feet flat on the floor. If it has wheels, lock them or use another chair.")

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
            objectName: "safety"
            anchors.centerIn: parent
            width: Math.min(parent.width - 64, 480)
            visible: !backend.safetyAccepted
            spacing: 16

            Caption { text: qsTr("Before you start"); font.pixelSize: 28 }
            Caption { text: win.safetyNote; horizontalAlignment: Text.AlignLeft; font.pixelSize: 16 }
            Caption { text: win.chairNote; horizontalAlignment: Text.AlignLeft; font.pixelSize: 16 }
            Button {
                id: accept
                objectName: "accept"
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 8
                text: qsTr("I understand")
                // Space belongs to the window's shortcut.
                focusPolicy: Qt.NoFocus
                leftPadding: 24
                rightPadding: 24
                background: Rectangle { color: theme.accent; radius: theme.radius; implicitHeight: 44 }
                contentItem: Label {
                    text: accept.text
                    color: theme.accentForeground
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: backend.acceptSafety()
            }
            Caption { text: qsTr("Or press Space") }
        }

        ColumnLayout {
            objectName: "home"
            anchors.centerIn: parent
            width: Math.min(parent.width - 64, 480)
            visible: backend.safetyAccepted && !backend.active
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
        width: Math.min(win.width - 48, 640)
        height: Math.min(win.height - 48, scroll.contentHeight + topPadding + bottomPadding)
        modal: true
        // Material dims a dark window with white.
        Overlay.modal: Rectangle { color: "#99000000" }
        focus: true
        padding: 24
        background: Rectangle {
            color: theme.background
            border.color: theme.colors.selection ?? theme.foreground
            radius: theme.radius
        }

        // A running session waits while its help is read.
        property bool holding: false
        onAboutToShow: {
            scroll.contentY = 0
            holding = backend.active && !backend.paused
            if (holding)
                backend.togglePaused()
        }
        onClosed: {
            if (holding && backend.active && backend.paused)
                backend.togglePaused()
            holding = false
        }

        contentItem: Flickable {
            id: scroll
            objectName: "scroll"
            focus: true
            clip: true
            contentHeight: content.implicitHeight
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: scroll.contentHeight > scroll.height ? ScrollBar.AlwaysOn : ScrollBar.AsNeeded }

            function scrollTo(y: real) { contentY = Math.max(0, Math.min(y, contentHeight - height)) }
            Keys.onUpPressed: scrollTo(contentY - 48)
            Keys.onDownPressed: scrollTo(contentY + 48)

            // The open help takes the window's keys, so it closes itself.
            Shortcut { sequence: "?"; enabled: help.visible; onActivated: help.close() }
            Shortcut { sequence: "Q"; enabled: help.visible; onActivated: Qt.quit() }

            ColumnLayout {
                id: content
                width: scroll.width - 16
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
                        { keys: "?", action: qsTr("Show or hide this help") },
                        { keys: "↑ ↓", action: qsTr("Scroll this help") },
                        { keys: "Q", action: qsTr("Quit") }
                    ]
                    delegate: RowLayout {
                        id: shortcut
                        required property var modelData
                        spacing: 24

                        Label {
                            Layout.preferredWidth: 64
                            text: shortcut.modelData.keys
                            color: theme.accent
                            font.bold: true
                        }
                        Label { Layout.fillWidth: true; wrapMode: Text.Wrap; text: shortcut.modelData.action }
                    }
                }

                Label { Layout.topMargin: 16; text: qsTr("Safety"); font.pixelSize: 18; font.bold: true }
                Label { objectName: "helpSafety"; Layout.fillWidth: true; wrapMode: Text.Wrap; text: win.safetyNote }
                Label { Layout.fillWidth: true; wrapMode: Text.Wrap; text: win.chairNote }

                Label { Layout.topMargin: 16; text: qsTr("Sources"); font.pixelSize: 18; font.bold: true }
                Label { Layout.fillWidth: true; wrapMode: Text.Wrap; text: qsTr("Click one, or press Tab and Enter, to open it in your browser.") }
                Repeater {
                    model: backend.sources
                    delegate: ColumnLayout {
                        id: source
                        required property int index
                        required property var modelData
                        objectName: "source" + index
                        Layout.fillWidth: true
                        Layout.topMargin: 4
                        spacing: 2
                        activeFocusOnTab: true
                        onActiveFocusChanged: {
                            if (!activeFocus)
                                return
                            if (y < scroll.contentY)
                                scroll.scrollTo(y)
                            else if (y + height > scroll.contentY + scroll.height)
                                scroll.scrollTo(y + height - scroll.height)
                        }
                        Keys.onReturnPressed: open()
                        Keys.onEnterPressed: open()
                        function open() { Qt.openUrlExternally(modelData.link) }

                        Label {
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                            text: source.modelData.title
                            color: theme.accent
                            font.bold: source.activeFocus
                            font.underline: true
                            HoverHandler { cursorShape: Qt.PointingHandCursor }
                            TapHandler { onTapped: source.open() }
                        }
                        Label { Layout.fillWidth: true; wrapMode: Text.Wrap; text: source.modelData.exercises }
                    }
                }
            }
        }
    }
}
