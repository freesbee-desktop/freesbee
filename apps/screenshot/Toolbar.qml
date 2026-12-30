pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Screenshot

// The toolbar (Super+Shift+5, Print, the app grid): what to capture, and the
// options. It floats at the bottom of the screen and goes away before the
// picture is taken.
Window {
    id: win

    property bool shown: false
    signal captureScreens()
    signal select()
    signal pick()
    signal closed()

    title: qsTr("Screenshot")
    flags: Qt.FramelessWindowHint
    color: "transparent"
    width: panel.implicitWidth
    height: panel.implicitHeight
    visible: false

    property bool pinned: false
    onShownChanged: show_()
    function show_() {
        if (shown && !pinned) {
            Screenshot.pin(win, false)
            pinned = true
        }
        visible = shown
        if (shown)
            requestActivate()
    }
    Component.onCompleted: show_()

    Rectangle {
        id: panel

        implicitWidth: column.implicitWidth + 24
        implicitHeight: column.implicitHeight + 20
        radius: 16
        color: Theme.surface
        border.color: Theme.border

        focus: true
        Keys.onEscapePressed: win.closed()

        ColumnLayout {
            id: column

            anchors.centerIn: parent
            spacing: 10

            RowLayout {
                spacing: 6

                Button {
                    iconName: Icons.x
                    iconOnly: true
                    variant: Button.Variant.Ghost
                    radius: Theme.radiusMd
                    Accessible.name: qsTr("Close")
                    onClicked: win.closed()
                }

                Rectangle { implicitWidth: 1; implicitHeight: 36; color: Theme.border }

                CaptureButton {
                    glyph: Icons.monitor
                    text: qsTr("Entire Screen")
                    onClicked: win.captureScreens()
                }
                CaptureButton {
                    glyph: Icons.appWindow
                    text: qsTr("Window")
                    enabled: Screenshot.canCaptureWindows
                    onClicked: win.pick()
                }
                CaptureButton {
                    glyph: Icons.selection
                    text: qsTr("Selection")
                    onClicked: win.select()
                }

                Rectangle { implicitWidth: 1; implicitHeight: 36; color: Theme.border }

                Button {
                    text: qsTr("Options")
                    iconName: options.visible ? Icons.caretDown : Icons.caretUp
                    variant: Button.Variant.Ghost
                    radius: Theme.radiusMd
                    onClicked: options.visible = !options.visible
                }
            }

            GridLayout {
                id: options

                visible: false
                columns: 2
                columnSpacing: 12
                rowSpacing: 8
                Layout.alignment: Qt.AlignHCenter

                Text {
                    text: qsTr("Save to")
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                }
                SegmentedControl {
                    readonly property var values: ["screenshots", "desktop", "clipboard"]
                    model: [qsTr("Screenshots"), qsTr("Desktop"), qsTr("Clipboard")]
                    currentIndex: Math.max(0, values.indexOf(Screenshot.saveTo))
                    onSelectionChanged: index => Screenshot.saveTo = values[index]
                }

                Text {
                    text: qsTr("Timer")
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                }
                SegmentedControl {
                    readonly property var values: [0, 5, 10]
                    model: [qsTr("None"), qsTr("5 seconds"), qsTr("10 seconds")]
                    currentIndex: Math.max(0, values.indexOf(Screenshot.delay))
                    onSelectionChanged: index => Screenshot.delay = values[index]
                }

                Item { implicitWidth: 1; implicitHeight: 1 }
                Toggle {
                    text: qsTr("Show the pointer")
                    checked: Screenshot.pointer
                    onToggled: Screenshot.pointer = checked
                }
            }

            Text {
                visible: options.visible
                Layout.alignment: Qt.AlignHCenter
                Layout.maximumWidth: 460
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
                text: Screenshot.saveTo === "clipboard"
                      ? qsTr("Screenshots go only to the clipboard, to paste into any app.")
                      : Screenshot.saveTo === "desktop"
                        ? qsTr("Screenshots are saved on the desktop and copied to the clipboard.")
                        : qsTr("Screenshots are saved in %1 and copied to the clipboard.").arg(Screenshot.screenshotsFolder)
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textXs
            }
        }
    }

    // A capture choice: its icon over its name, as in macOS.
    component CaptureButton: Rectangle {
        id: button

        property string glyph
        property string text
        signal clicked()

        implicitWidth: Math.max(84, label.implicitWidth + 20)
        implicitHeight: 58
        radius: Theme.radiusMd
        opacity: enabled ? 1 : 0.4
        color: area.pressed ? Theme.borderStrong : area.containsMouse ? Theme.hover : "transparent"
        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: text
        Keys.onSpacePressed: clicked()
        Keys.onReturnPressed: clicked()

        Column {
            anchors.centerIn: parent
            spacing: 4

            Icon {
                anchors.horizontalCenter: parent.horizontalCenter
                name: button.glyph
                size: FreesbeeTheme.iconLg
                color: Theme.textPrimary
            }
            Text {
                id: label
                anchors.horizontalCenter: parent.horizontalCenter
                text: button.text
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textXs
            }
        }

        MouseArea {
            id: area
            anchors.fill: parent
            hoverEnabled: true
            enabled: button.enabled
            onClicked: button.clicked()
        }
    }
}
