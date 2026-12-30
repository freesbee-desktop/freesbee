import QtQuick
import QtQuick.Layouts
import Freesbee.UI

// The low battery warning: "low" at 10% and "critical" at 5%, while running
// on battery. BatteryWarning shows it in a window of its own over everything;
// the desktop preview shows it too.
Rectangle {
    id: root

    property string level: "low"     // "low" or "critical"
    property int percent: 10
    property bool canSuspend: false

    signal dismissed()
    signal sleepRequested()

    readonly property bool critical: level === "critical"

    width: 360
    height: content.implicitHeight + Theme.sp4 * 2
    radius: Theme.radiusLg
    color: FreesbeeTheme.raised
    border.color: critical ? Theme.error : FreesbeeTheme.edge
    border.width: 1

    // A banner, like the notifications below it: level 1.
    ElevationShadow {
        level: 1
        radius: root.radius
    }

    LitEdge {
        cornerRadius: root.radius
    }

    Accessible.role: Accessible.AlertMessage
    Accessible.name: title.text + ". " + body.text

    RowLayout {
        id: content

        anchors { left: parent.left; right: parent.right; top: parent.top; margins: Theme.sp4 }
        spacing: Theme.sp3

        Rectangle {
            Layout.alignment: Qt.AlignTop
            width: 36
            height: 36
            radius: 18
            color: root.critical ? Theme.errorSubtle : Theme.warningSubtle

            Icon {
                anchors.centerIn: parent
                name: root.critical ? Icons.batteryWarning : Icons.batteryLow
                size: FreesbeeTheme.iconMd
                color: root.critical ? Theme.error : Theme.warning
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: Theme.sp1

            Text {
                id: title
                Layout.fillWidth: true
                text: root.critical ? qsTr("Battery almost empty") : qsTr("Low battery")
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                font.weight: Font.DemiBold
            }
            Text {
                id: body
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: root.critical
                      ? qsTr("%1% left. Plug in your computer now, or save your work: it turns off when the battery runs out.").arg(root.percent)
                      : qsTr("%1% left. Plug in your computer soon.").arg(root.percent)
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
            }
            Row {
                Layout.topMargin: Theme.sp2
                visible: root.critical && root.canSuspend
                spacing: Theme.sp2

                Button {
                    text: qsTr("Sleep")
                    variant: Button.Variant.Outlined
                    size: Button.Size.Sm
                    onClicked: root.sleepRequested()
                }
            }
        }

        Button {
            Layout.alignment: Qt.AlignTop
            iconName: Icons.x
            iconOnly: true
            variant: Button.Variant.Ghost
            size: Button.Size.Sm
            Accessible.name: qsTr("Dismiss")
            onClicked: root.dismissed()
        }
    }
}
