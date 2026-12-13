import QtQuick
import Freesbee.UI

// Full-screen app grid: search, categories and every installed app.
// Opened by the Apps button in the bottom bar.
Rectangle {
    id: root

    property string category: "all"

    signal launch(var app)

    // Opaque: the app grid is its own screen, not a layer over the desktop.
    // Light mode uses the brand off-white, like the default wallpaper.
    color: Theme.dark ? "#0B141F" : FreesbeeTheme.offWhite

    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: 56
        spacing: 24

        SearchInput {
            id: search
            width: 520
            anchors.horizontalCenter: parent.horizontalCenter
            placeholder: qsTr("Search apps…")
        }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 8

            Repeater {
                model: Apps.categories

                delegate: Chip {
                    required property var modelData

                    text: modelData.name
                    selected: root.category === modelData.id
                    onClicked: root.category = modelData.id
                }
            }
        }

        Grid {
            anchors.horizontalCenter: parent.horizontalCenter
            columns: 6
            columnSpacing: 16
            rowSpacing: 22

            Repeater {
                model: Apps.filtered(root.category, search.text)

                delegate: Column {
                    id: tile

                    required property var modelData

                    width: 136
                    spacing: 10
                    opacity: tileHover.hovered ? 0.85 : 1

                    Accessible.role: Accessible.Button
                    Accessible.name: tile.modelData.name

                    AppIcon {
                        anchors.horizontalCenter: parent.horizontalCenter
                        size: 72
                        icon: tile.modelData.icon
                        tint: tile.modelData.tint
                    }

                    Text {
                        width: parent.width
                        text: tile.modelData.name
                        horizontalAlignment: Text.AlignHCenter
                        elide: Text.ElideRight
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                        color: Theme.dark ? "#E6EBF0" : Theme.textPrimary
                    }

                    HoverHandler { id: tileHover }
                    TapHandler { onTapped: root.launch(tile.modelData) }
                }
            }
        }
    }
}
