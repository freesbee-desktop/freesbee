import QtQuick
import QtQuick.Controls.Basic as QQC
import Freesbee.UI

// The month calendar that opens under the clock: today marked, arrows to
// move between months. Day and month names follow the system locale.
// TODO: events from a calendar app.
Rectangle {
    id: root

    property date today: new Date()
    property int month: today.getMonth()
    property int year: today.getFullYear()

    // Back to the current month, each time it opens.
    function reset() {
        today = new Date()
        month = today.getMonth()
        year = today.getFullYear()
    }

    function shift(delta) {
        const d = new Date(year, month + delta, 1)
        month = d.getMonth()
        year = d.getFullYear()
    }

    width: 300
    implicitHeight: column.implicitHeight + 28
    radius: 14
    color: FreesbeeTheme.raised
    border.color: FreesbeeTheme.edge
    border.width: 1

    ElevationShadow {
        level: 2
        radius: root.radius
    }

    LitEdge {
        cornerRadius: root.radius
    }

    Accessible.role: Accessible.Dialog
    Accessible.name: qsTr("Calendar")

    Column {
        id: column

        anchors.fill: parent
        anchors.margins: 14
        spacing: 10

        Item {
            width: parent.width
            height: 28

            Text {
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                text: new Date(root.year, root.month, 1).toLocaleDateString(Qt.locale(), "MMMM yyyy")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textBase
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }

            Row {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2

                Button {
                    iconName: Icons.caretLeft
                    iconOnly: true
                    size: Button.Size.Sm
                    variant: Button.Variant.Ghost
                    Accessible.name: qsTr("Previous month")
                    onClicked: root.shift(-1)
                }

                Button {
                    iconName: Icons.caretRight
                    iconOnly: true
                    size: Button.Size.Sm
                    variant: Button.Variant.Ghost
                    Accessible.name: qsTr("Next month")
                    onClicked: root.shift(1)
                }
            }
        }

        QQC.DayOfWeekRow {
            width: parent.width
            locale: Qt.locale()
            delegate: Text {
                required property string shortName
                text: shortName
                horizontalAlignment: Text.AlignHCenter
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textXs
                font.weight: Font.DemiBold
                color: Theme.textSecondary
            }
        }

        QQC.MonthGrid {
            width: parent.width
            month: root.month
            year: root.year
            locale: Qt.locale()
            spacing: 2

            delegate: Rectangle {
                required property var model

                readonly property bool isToday: model.today

                implicitWidth: 36
                implicitHeight: 32
                radius: 8
                color: isToday ? Theme.primary : "transparent"

                Text {
                    anchors.centerIn: parent
                    text: parent.model.day
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                    font.weight: parent.isToday ? Font.Bold : Font.Normal
                    color: parent.isToday ? Theme.textOnPrimary
                         : parent.model.month === root.month ? Theme.textPrimary
                         : Theme.textDisabled
                }
            }
        }
    }
}
