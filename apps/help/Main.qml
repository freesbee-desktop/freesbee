import QtQuick
import Freesbee.UI

FreesbeeWindow {
    id: window

    width: 940
    height: 660
    minimumWidth: 560
    minimumHeight: 360
    visible: true
    title: qsTr("Help")
    menus: view.menus

    HelpView {
        id: view
        anchors.fill: parent
        focus: true
        onCloseRequested: window.close()
    }
}
