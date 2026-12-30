import QtQuick
import Freesbee.UI

// Full-screen app grid: search, categories and every installed app.
// Opened by the Apps button in the bottom bar; freesbee-shell shows it in its
// own window (AppGridWindow), the desktop preview inside its one window.
Rectangle {
    id: root

    property string category: "all"

    signal launch(var app)

    // Opaque: the app grid is its own screen, not a layer over the desktop.
    // Light mode uses the brand off-white, like the default wallpaper.
    color: Theme.dark ? "#0B141F" : FreesbeeTheme.offWhite

    // The apps shown for the chosen category and search.
    readonly property var results: Apps.filtered(root.category, search.text)

    // Back to a clean grid with the cursor in the search field, each time the
    // grid opens.
    function reset() {
        search.text = ""
        root.category = "all"
        flick.contentY = 0
        root.focusSearch()
    }

    // SearchInput has no focus function, so find its text field.
    // TODO: use one once Mahina's SearchInput has it.
    function focusSearch() {
        const find = item => {
            if (item.hasOwnProperty("placeholderText"))
                return item
            for (const child of item.children) {
                const found = find(child)
                if (found)
                    return found
            }
            return null
        }
        const field = find(search)
        if (field)
            field.forceActiveFocus()
    }

    // Enter starts the first app found.
    Keys.onReturnPressed: if (root.results.length > 0) root.launch(root.results[0])
    Keys.onEnterPressed: if (root.results.length > 0) root.launch(root.results[0])

    Column {
        id: header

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
    }

    // Scrolls when there are more apps than fit.
    Flickable {
        id: flick

        anchors.top: header.bottom
        anchors.topMargin: 24
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        contentHeight: grid.height + 24
        boundsBehavior: Flickable.StopAtBounds
        clip: true

        Grid {
            id: grid

            anchors.horizontalCenter: parent.horizontalCenter
            // Up to six columns, fewer on narrow screens.
            columns: Math.max(1, Math.min(6, Math.floor((root.width - 64) / (136 + 16))))
            columnSpacing: 16
            rowSpacing: 22

            Repeater {
                model: root.results

                delegate: Item {
                    id: tile

                    required property var modelData

                    width: 136
                    height: tileColumn.implicitHeight
                    opacity: tileHover.hovered ? 0.85 : 1

                    Accessible.role: Accessible.Button
                    Accessible.name: tile.modelData.name
                    Accessible.description: tile.modelData.comment ?? ""

                    Column {
                        id: tileColumn

                        width: parent.width
                        spacing: 10

                        AppIcon {
                            anchors.horizontalCenter: parent.horizontalCenter
                            size: 72
                            icon: tile.modelData.icon
                            source: tile.modelData.iconSource ?? ""
                            plate: tile.modelData.plate ?? true
                            square: tile.modelData.square ?? false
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
                    }

                    HoverHandler { id: tileHover }
                    TapHandler { onTapped: root.launch(tile.modelData) }

                    // Installed apps (with a .desktop file) can go on the desktop.
                    ContextMenu {
                        anchor: tile
                        model: [
                            { label: qsTr("Open"), action: "open" },
                            null,
                            { label: qsTr("Add to Desktop"), icon: Icons.plus, action: "desktop",
                              disabled: !(tile.modelData.path && DesktopFolder.active) }
                        ]
                        onTriggered: (index, item) => {
                            if (item.action === "open")
                                root.launch(tile.modelData)
                            else if (item.action === "desktop")
                                DesktopFolder.addApp(tile.modelData.path)
                        }
                    }
                }
            }
        }
    }
}
