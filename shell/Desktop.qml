import QtQuick
import QtQuick.Window
import Freesbee.UI
import Freesbee.Shell

// Desktop window: the wallpaper and the desktop shortcuts, behind every other
// window. main.cpp puts it on the background layer (layer-shell) over the
// whole screen, under the bars.
Window {
    id: desktop

    // Height of the top bar, so the shortcuts start below it.
    property int topInset: 0

    visible: false
    title: qsTr("Freesbee desktop")
    flags: Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus

    Component.onCompleted: FreesbeeTheme.apply()

    Wallpaper {
        id: wallpaper
        anchors.fill: parent
    }

    DesktopIcons {
        x: 20
        y: desktop.topInset + 20
        onLight: wallpaper.light
        onActivated: command => {
            if (command !== "")
                System.launch(command)
        }
    }
}
