import QtQuick
import QtQuick.Window
import Mahina

// Base window for freesbee apps: applies the freesbee theme and paints the
// themed background. Set `visible: true` as with any Window.
Window {
    color: Theme.background
    minimumWidth: 320
    minimumHeight: 200

    Component.onCompleted: FreesbeeTheme.apply()
}
