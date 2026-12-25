pragma ComponentBehavior: Bound
import QtQuick
import Freesbee.UI
import Freesbee.Settings

// Settings: a sidebar of sections (with a search field) and the open
// section's page, as in macOS System Settings. Every change applies at once;
// there is no Apply button.
Item {
    id: root

    signal closeRequested()

    // The sections, in sidebar order. keywords help search find options that
    // are not in the section's name.
    readonly property var sections: [
        { id: "appearance", label: qsTr("Appearance"), glyph: Icons.circleHalf,
          keywords: qsTr("dark light mode theme color accent") },
        { id: "wallpaper", label: qsTr("Wallpaper"), glyph: Icons.image,
          keywords: qsTr("background picture photo desktop") },
        { id: "desktop", label: qsTr("Desktop"), glyph: Icons.desktop,
          keywords: qsTr("home trash icons folder") },
        { id: "keyboard", label: qsTr("Keyboard"), glyph: Icons.keyboard,
          keywords: qsTr("layout language input source caps lock repeat typing shortcut") },
        { id: "mouse", label: qsTr("Mouse & Touchpad"), glyph: Icons.mouse,
          keywords: qsTr("pointer cursor speed scroll natural tap click trackpad left-handed") },
        { id: "apps", label: qsTr("Default Apps"), glyph: Icons.squaresFour,
          keywords: qsTr("browser web mail terminal files text editor pictures images photos video music pdf open with") },
        { id: "about", label: qsTr("About"), glyph: Icons.info,
          keywords: qsTr("version freebsd computer name processor memory graphics storage disk") }
    ]

    property string current: SettingsSystem.startPage || "appearance"
    readonly property var currentSection: sections.find(s => s.id === current) ?? sections[0]
    readonly property string title: currentSection.label

    readonly property var shown: {
        const q = search.text.trim().toLowerCase()
        if (q === "")
            return sections
        return sections.filter(s => (s.label + " " + s.keywords).toLowerCase().indexOf(q) >= 0)
    }

    // Mahina's SearchInput does not pass focus on to its text field, so find
    // the field. TODO: a focus forwarding SearchInput in Mahina.
    function focusSearch() {
        const find = item => {
            if (item.placeholderText !== undefined)
                return item
            for (let i = 0; i < item.children.length; ++i) {
                const found = find(item.children[i])
                if (found)
                    return found
            }
            return null
        }
        const field = find(search)
        if (field) {
            field.forceActiveFocus()
            field.selectAll()
        }
    }

    function show(id) {
        if (sections.some(s => s.id === id))
            current = id
    }

    readonly property var menus: [
        { label: qsTr("File"), items: [
            { label: qsTr("Close Window"), shortcut: "Ctrl+W", action: function() { root.closeRequested() } }
        ]},
        { label: qsTr("Edit"), items: [
            { label: qsTr("Find"), shortcut: "Ctrl+F", action: function() { root.focusSearch() } }
        ]},
        { label: qsTr("View"), items: root.sections.map((s, i) => ({
            label: s.label, shortcut: "Ctrl+" + (i + 1), action: function() { root.show(s.id) }
        }))}
    ]

    Shortcut { sequence: "Ctrl+W"; onActivated: root.closeRequested() }
    Shortcut { sequence: "Ctrl+Q"; onActivated: Qt.quit() }
    Shortcut { sequence: "Ctrl+F"; onActivated: root.focusSearch() }
    Repeater {
        model: root.sections
        delegate: Item {
            required property var modelData
            required property int index
            Shortcut { sequence: "Ctrl+" + (index + 1); onActivated: root.show(modelData.id) }
        }
    }

    // --------------------------------------------------------------- Sidebar
    component SidebarItem: Rectangle {
        id: item

        property string label: ""
        property string glyph: ""
        property bool selected: false
        signal clicked()

        width: parent ? parent.width : 0
        height: 30
        radius: Theme.radiusSm
        color: selected ? Qt.rgba(Qt.color(Theme.primary).r, Qt.color(Theme.primary).g, Qt.color(Theme.primary).b, 0.14)
             : hover.hovered ? Theme.hover : "transparent"

        Accessible.role: Accessible.Button
        Accessible.name: label

        Row {
            anchors { left: parent.left; leftMargin: Theme.sp2; verticalCenter: parent.verticalCenter }
            spacing: Theme.sp2

            Icon {
                anchors.verticalCenter: parent.verticalCenter
                name: item.glyph
                size: 16
                color: item.selected ? Theme.primary : Theme.textSecondary
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: item.label
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                font.weight: item.selected ? Font.Medium : Font.Normal
            }
        }

        HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: item.clicked() }
    }

    Rectangle {
        id: sidebar

        anchors { left: parent.left; top: parent.top; bottom: parent.bottom }
        width: 210
        color: Theme.panel

        Rectangle { anchors { right: parent.right; top: parent.top; bottom: parent.bottom } width: 1; color: Theme.border }

        SearchInput {
            id: search
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: Theme.sp2; topMargin: Theme.sp3 }
            placeholder: qsTr("Search")
            Keys.onReturnPressed: if (root.shown.length > 0) root.show(root.shown[0].id)
            Keys.onEscapePressed: text = ""
        }

        Column {
            anchors { left: parent.left; right: parent.right; top: search.bottom; margins: Theme.sp2; topMargin: Theme.sp3 }
            spacing: 2

            Repeater {
                model: root.shown
                delegate: SidebarItem {
                    required property var modelData
                    label: modelData.label
                    glyph: modelData.glyph
                    selected: root.current === modelData.id
                    onClicked: root.show(modelData.id)
                }
            }

            Text {
                visible: root.shown.length === 0
                width: parent.width
                leftPadding: Theme.sp2
                text: qsTr("No results")
                color: Theme.textDisabled
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
            }
        }
    }

    // ----------------------------------------------------------------- Page
    Component { id: appearancePage; AppearancePage {} }
    Component { id: wallpaperPage; WallpaperPage {} }
    Component { id: desktopPage; DesktopPage {} }
    Component { id: keyboardPage; KeyboardPage {} }
    Component { id: mousePage; PointerPage {} }
    Component { id: appsPage; DefaultAppsPage {} }
    Component { id: aboutPage; AboutPage {} }

    Loader {
        id: page
        anchors { left: sidebar.right; right: parent.right; top: parent.top; bottom: parent.bottom }
        sourceComponent: ({ appearance: appearancePage, wallpaper: wallpaperPage,
                            desktop: desktopPage, keyboard: keyboardPage,
                            mouse: mousePage, apps: appsPage, about: aboutPage })[root.currentSection.id]
    }
}
