import QtQuick
import Freesbee.UI   // freesbee theme and components; Mahina's types come with it

FreesbeeWindow {
    id: window

    width: 480
    height: 360
    visible: true
    title: qsTr("Hello, Freesbee")

    property int clicks: 0

    Column {
        anchors.centerIn: parent
        spacing: 20

        Logo {
            size: 96
            dark: Theme.dark
            anchors.horizontalCenter: parent.horizontalCenter
        }

        Text {
            text: qsTr("Hello, Freesbee")
            anchors.horizontalCenter: parent.horizontalCenter
            font.family: Theme.fontFamily
            font.pixelSize: 24
            font.weight: Font.Bold
            color: Theme.textPrimary
        }

        Text {
            text: window.clicks === 0
                  ? qsTr("Made for FreeBSD.")
                  : window.clicks === 1 ? qsTr("Clicked once.")
                  : qsTr("Clicked %1 times.").arg(window.clicks)
            anchors.horizontalCenter: parent.horizontalCenter
            font.family: Theme.fontFamily
            font.pixelSize: 14
            color: Theme.textSecondary
        }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 8

            // Mahina's Button, re-exported by Freesbee.UI.
            Button {
                text: qsTr("Click me")
                onClicked: window.clicks++
            }

            Button {
                text: Theme.dark ? qsTr("Light mode") : qsTr("Dark mode")
                onClicked: Theme.dark = !Theme.dark
            }
        }
    }
}
