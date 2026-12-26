pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Screenshot

// The open windows side by side, each in its own picture (without what
// covers it): click one to keep it, Esc to cancel.
Window {
    id: win

    required property var target
    signal cancelled()
    signal chosen(int index)

    title: qsTr("Screenshot Window")
    screen: target
    flags: Qt.FramelessWindowHint
    color: "#B30E1A27"
    x: target.virtualX
    y: target.virtualY
    width: target.width
    height: target.height
    visible: false

    Component.onCompleted: {
        Screenshot.pin(win, true)
        if (!Screenshot.layerShell && Screenshot.available && Qt.platform.pluginName !== "offscreen")
            visibility = Window.FullScreen
        visible = true
        requestActivate()
        grid.forceActiveFocus()
    }

    MouseArea {
        anchors.fill: parent
        onClicked: win.cancelled()
    }

    Text {
        id: heading
        anchors.horizontalCenter: parent.horizontalCenter
        y: 56
        text: Screenshot.windows.length > 0 ? qsTr("Click a window to capture it · Esc to cancel")
                                            : qsTr("There are no open windows to capture · Esc to close")
        color: "white"
        font.family: Theme.fontFamily
        font.pixelSize: Theme.textLg
        font.weight: Font.DemiBold
    }

    GridView {
        id: grid

        readonly property int columns: Math.max(1, Math.min(count, Math.floor((win.width - 96) / cellWidth)))
        anchors.top: heading.bottom
        anchors.topMargin: 40
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 40
        anchors.horizontalCenter: parent.horizontalCenter
        width: columns * cellWidth
        cellWidth: 340
        cellHeight: 280
        interactive: contentHeight > height
        clip: true
        focus: true
        keyNavigationEnabled: true
        model: Screenshot.windows
        Keys.onEscapePressed: win.cancelled()
        Keys.onReturnPressed: if (currentIndex >= 0) win.chosen(currentIndex)

        delegate: Item {
            id: card

            required property var modelData
            required property int index
            readonly property bool current: hover.hovered || (GridView.isCurrentItem && grid.activeFocus)

            width: grid.cellWidth
            height: grid.cellHeight

            Rectangle {
                anchors.fill: shot
                anchors.margins: -8
                radius: 14
                color: card.current ? "#33FFFFFF" : "transparent"
                border.color: card.current ? "#F5B700" : "transparent"
                border.width: 2
            }

            Image {
                id: shot
                anchors.horizontalCenter: parent.horizontalCenter
                y: 16
                width: 300
                height: 200
                source: "image://screenshot/window/" + card.index
                sourceSize: Qt.size(600, 400)
                fillMode: Image.PreserveAspectFit
                cache: false
                smooth: true
            }

            Text {
                anchors.top: shot.bottom
                anchors.topMargin: 14
                anchors.horizontalCenter: parent.horizontalCenter
                width: parent.width - 32
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideMiddle
                text: card.modelData.title || card.modelData.appId
                color: "white"
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
            }

            HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: win.chosen(card.index) }
        }
    }
}
