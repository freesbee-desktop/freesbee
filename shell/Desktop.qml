import QtQuick
import QtQuick.Window
import Freesbee.UI
import Freesbee.Shell

// Desktop window: the wallpaper and the desktop's items (DesktopIcons),
// behind every other window. main.cpp puts it on the background layer (layer-shell) over the
// whole screen, under the bars.
Window {
    id: desktop

    // Heights of the bars, so the items stay between them.
    property int topInset: 0
    property int bottomInset: 0

    visible: false
    title: qsTr("Freesbee desktop")
    flags: Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus

    Component.onCompleted: FreesbeeTheme.apply()

    Wallpaper {
        id: wallpaper
        anchors.fill: parent
        source: FreesbeeSettings.wallpaperUrl
    }

    BarShadows {
        anchors.fill: parent
        topInset: desktop.topInset
        bottomInset: desktop.bottomInset
    }

    DesktopIcons {
        anchors.fill: parent
        anchors.topMargin: desktop.topInset
        anchors.bottomMargin: desktop.bottomInset
        onLight: wallpaper.light
    }
}
