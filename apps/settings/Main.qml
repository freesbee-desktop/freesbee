import QtQuick
import Freesbee.UI

FreesbeeWindow {
    id: window

    width: 820
    height: 580
    minimumWidth: 640
    minimumHeight: 420
    visible: true
    title: view.title
    menus: view.menus
    helpPage: "settings"
    appName: qsTr("Settings")

    SettingsView {
        id: view
        anchors.fill: parent
        onCloseRequested: window.close()
    }
}
