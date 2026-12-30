import QtQuick
import QtQuick.Layouts
import Freesbee.UI

// Asks before restarting, shutting down or logging out, and goes ahead by
// itself after a minute (as when walking away from the computer). A panel of
// TopMenus over a dimmed screen.
Item {
    id: root

    // "restart", "shutDown" or "logOut"; "" hides the dialog.
    property string action: ""
    readonly property int seconds: 60
    property int remaining: seconds

    signal confirmed(string action)
    signal cancelled()

    visible: action !== ""
    onActionChanged: {
        root.remaining = root.seconds
        countdown.restart()
    }

    readonly property var texts: ({
        restart:  { title: qsTr("Restart the computer now?"),
                    later: n => n === 1 ? qsTr("It restarts in 1 second.") : qsTr("It restarts in %1 seconds.").arg(n),
                    button: qsTr("Restart") },
        shutDown: { title: qsTr("Shut down the computer now?"),
                    later: n => n === 1 ? qsTr("It shuts down in 1 second.") : qsTr("It shuts down in %1 seconds.").arg(n),
                    button: qsTr("Shut Down") },
        logOut:   { title: qsTr("Log out now?"),
                    later: n => n === 1 ? qsTr("You are logged out in 1 second.") : qsTr("You are logged out in %1 seconds.").arg(n),
                    button: qsTr("Log Out") }
    })
    readonly property var text: texts[action] ?? texts.shutDown

    Timer {
        id: countdown
        interval: 1000
        repeat: true
        running: root.visible
        onTriggered: {
            root.remaining -= 1
            if (root.remaining <= 0) {
                stop()
                root.confirmed(root.action)
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.overlay
        // A click outside the card cancels.
        MouseArea { anchors.fill: parent; onClicked: root.cancelled() }
    }

    Rectangle {
        id: dialogCard
        anchors.centerIn: parent
        width: 380
        height: content.implicitHeight + Theme.sp5 * 2
        radius: Theme.radiusLg
        color: FreesbeeTheme.raised
        border.color: FreesbeeTheme.edge
        border.width: 1

        ElevationShadow {
            level: 3
            radius: dialogCard.radius
        }

        LitEdge {
            cornerRadius: dialogCard.radius
        }

        MouseArea { anchors.fill: parent }

        ColumnLayout {
            id: content

            anchors { left: parent.left; right: parent.right; top: parent.top; margins: Theme.sp5 }
            spacing: Theme.sp2

            Icon {
                name: root.action === "logOut" ? Icons.signOut : Icons.power
                size: FreesbeeTheme.iconXl
                color: Theme.textPrimary
            }
            Text {
                Layout.fillWidth: true
                Layout.topMargin: Theme.sp1
                wrapMode: Text.Wrap
                text: root.text.title
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textBase
                font.weight: Font.DemiBold
            }
            Text {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: root.text.later(root.remaining)
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                Layout.topMargin: Theme.sp3
                spacing: Theme.sp2

                Button {
                    text: qsTr("Cancel")
                    variant: Button.Variant.Outlined
                    size: Button.Size.Sm
                    onClicked: root.cancelled()
                }
                Button {
                    text: root.text.button
                    variant: root.action === "logOut" ? Button.Variant.Filled : Button.Variant.Danger
                    size: Button.Size.Sm
                    onClicked: {
                        countdown.stop()
                        root.confirmed(root.action)
                    }
                }
            }
        }
    }
}
