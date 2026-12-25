import QtQuick
import Freesbee.UI

FreesbeeWindow {
    id: window

    width: 1000
    height: 680
    minimumWidth: 640
    minimumHeight: 420
    visible: true
    title: qsTr("Packages")
    menus: view.menus
    helpPage: "packages"
    appName: qsTr("Packages")

    PackagesView {
        id: view
        anchors.fill: parent
        focus: true
        onCloseRequested: window.close()
    }
}
