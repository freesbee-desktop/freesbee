import QtQuick
import Freesbee.UI

FreesbeeWindow {
    width: 340
    height: view.implicitHeight
    minimumWidth: 300
    minimumHeight: view.implicitHeight
    visible: true
    title: qsTr("Calculator")
    menus: view.menus
    helpPage: "calculator"
    appName: qsTr("Calculator")

    CalculatorView {
        id: view
        anchors.fill: parent
        focus: true
    }
}
