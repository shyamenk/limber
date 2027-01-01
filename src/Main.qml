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

    // Stretches the animation; the tests shorten it.
    property real pace: 1
    readonly property bool rightToLeft: Qt.application.layoutDirection === Qt.RightToLeft

    Shortcut { sequence: "?"; onActivated: help.opened ? help.close() : help.open() }
    Shortcut { sequence: "Q"; onActivated: Qt.quit() }
    Shortcut { sequence: "Space"; enabled: backend.animated; onActivated: backend.togglePaused() }
    Shortcut { sequence: "A"; onActivated: backend.toggleAnimated() }
    Shortcut { sequence: "Left"; onActivated: backend.showOther() }
    Shortcut { sequence: "Right"; onActivated: backend.showOther() }

    component Pose: Figure {
        exercise: backend.exercise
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
            anchors.fill: parent
            anchors.margins: 32
            spacing: 8

            Caption { text: backend.name; font.pixelSize: 28 }

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                Pose {
                    objectName: "moving"
                    anchors.fill: parent
                    visible: backend.animated

                    SequentialAnimation on progress {
                        running: backend.animated
                        paused: running && backend.paused
                        loops: Animation.Infinite
                        PauseAnimation { duration: 1000 * win.pace }
                        NumberAnimation { from: 0; to: 1; duration: 1800 * win.pace; easing.type: Easing.InOutSine }
                        PauseAnimation { duration: 2500 * win.pace }
                        NumberAnimation { from: 1; to: 0; duration: 1800 * win.pace; easing.type: Easing.InOutSine }
                    }
                }

                RowLayout {
                    anchors.fill: parent
                    visible: !backend.animated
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
                            progress: 1
                        }
                        Caption { text: qsTr("Hold") }
                    }
                }
            }

            Caption { text: backend.cue; font.pixelSize: 18 }
            Caption { text: backend.mistake }
            Caption { text: backend.feel }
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
                    { keys: "Space", action: qsTr("Pause or resume") },
                    { keys: "← →", action: qsTr("Show the other exercise") },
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
