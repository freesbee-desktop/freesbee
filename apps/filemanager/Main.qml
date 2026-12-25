import QtQuick
import Freesbee.UI

FreesbeeWindow {
    id: window

    width: 920
    height: 580
    minimumWidth: 520
    minimumHeight: 320
    visible: true
    title: view.title
    menus: view.menus
    helpPage: "filemanager"
    appName: qsTr("Files")

    FilesView {
        id: view
        anchors.fill: parent
        onCloseRequested: window.close()
    }
}
