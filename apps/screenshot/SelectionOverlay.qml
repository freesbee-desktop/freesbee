import QtQuick
import Freesbee.UI
import Freesbee.Screenshot

// Covers one screen with a still picture of it: drag to pick the part to
// keep, Esc to cancel. The picture was taken before, so menus and tooltips
// stay as they were, and nothing moves while you choose.
Window {
    id: win

    required property var target   // the screen (Qt.application.screens[i])
    signal cancelled()
    signal chosen(rect area, size view)

    title: qsTr("Screenshot Selection")
    screen: target
    flags: Qt.FramelessWindowHint
    color: "black"
    x: target.virtualX
    y: target.virtualY
    width: target.width
    height: target.height
    visible: false

    // In logical pixels of this screen.
    property rect area: Qt.rect(0, 0, 0, 0)
    property point start
    property bool dragging: false
    readonly property real scale: target.devicePixelRatio || 1

    Component.onCompleted: {
        Screenshot.pin(win, true)
        if (!Screenshot.layerShell && Screenshot.available && Qt.platform.pluginName !== "offscreen")
            visibility = Window.FullScreen
        visible = true
        requestActivate()
        keys.forceActiveFocus()
    }

    Image {
        anchors.fill: parent
        source: "image://screenshot/screen/" + encodeURIComponent(win.target.name)
        cache: false
        smooth: true
        fillMode: Image.Stretch
    }

    // Dim everything but the selection.
    readonly property color shade: "#73000000"
    Rectangle { x: 0; y: 0; width: parent.width; height: win.area.y; color: win.shade }
    Rectangle { x: 0; y: win.area.y + win.area.height; width: parent.width; height: parent.height - y; color: win.shade }
    Rectangle { x: 0; y: win.area.y; width: win.area.x; height: win.area.height; color: win.shade }
    Rectangle { x: win.area.x + win.area.width; y: win.area.y; width: parent.width - x; height: win.area.height; color: win.shade }

    Rectangle {
        visible: win.area.width > 0
        x: win.area.x - 1
        y: win.area.y - 1
        width: win.area.width + 2
        height: win.area.height + 2
        color: "transparent"
        border.color: "white"
        border.width: 1
    }

    // The size in the picture's pixels.
    Rectangle {
        visible: win.dragging && win.area.width > 0
        x: Math.min(win.area.x + win.area.width + 8, parent.width - width - 8)
        y: Math.min(win.area.y + win.area.height + 8, parent.height - height - 8)
        width: sizeText.implicitWidth + 14
        height: sizeText.implicitHeight + 8
        radius: 6
        color: "#CC0E1A27"

        Text {
            id: sizeText
            anchors.centerIn: parent
            text: qsTr("%1 × %2").arg(Math.round(win.area.width * win.scale)).arg(Math.round(win.area.height * win.scale))
            color: "white"
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textXs
            font.features: { "tnum": 1 }
        }
    }

    Rectangle {
        visible: !win.dragging && win.area.width === 0
        anchors.horizontalCenter: parent.horizontalCenter
        y: 48
        width: hint.implicitWidth + 28
        height: hint.implicitHeight + 16
        radius: height / 2
        color: "#CC0E1A27"

        Text {
            id: hint
            anchors.centerIn: parent
            text: qsTr("Drag to select an area · Esc to cancel")
            color: "white"
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
        }
    }

    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.CrossCursor
        onPressed: mouse => {
            win.start = Qt.point(mouse.x, mouse.y)
            win.area = Qt.rect(mouse.x, mouse.y, 0, 0)
            win.dragging = true
        }
        onPositionChanged: mouse => {
            if (!win.dragging)
                return
            const x = Math.max(0, Math.min(mouse.x, win.width))
            const y = Math.max(0, Math.min(mouse.y, win.height))
            win.area = Qt.rect(Math.min(win.start.x, x), Math.min(win.start.y, y),
                               Math.abs(x - win.start.x), Math.abs(y - win.start.y))
        }
        onReleased: {
            win.dragging = false
            // A click, or a slip of the hand: start again.
            if (win.area.width < 4 || win.area.height < 4) {
                win.area = Qt.rect(0, 0, 0, 0)
                return
            }
            win.chosen(win.area, Qt.size(win.width, win.height))
        }
    }

    Item {
        id: keys
        focus: true
        Keys.onEscapePressed: win.cancelled()
    }
}
