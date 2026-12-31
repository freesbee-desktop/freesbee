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
        { id: "wifi", label: qsTr("Wi-Fi"), glyph: Icons.wifiHigh,
          keywords: qsTr("wireless network internet wlan join password hotspot") },
        { id: "network", label: qsTr("Network"), glyph: Icons.network,
          keywords: qsTr("ethernet cable wired lan internet ip address dhcp router gateway dns usb tethering") },
        { id: "appearance", label: qsTr("Appearance"), glyph: Icons.circleHalf,
          keywords: qsTr("dark light mode theme color accent") + " " + qsTr("wallpaper background picture photo desktop lock screen") },
        { id: "desktop", label: qsTr("Desktop"), glyph: Icons.desktop,
          keywords: qsTr("home trash icons folder") },
        { id: "displays", label: qsTr("Displays"), glyph: Icons.monitor,
          keywords: qsTr("screen monitor resolution scale size zoom refresh rate hz rotation arrangement external") },
        { id: "sound", label: qsTr("Sound"), glyph: Icons.speakerHigh,
          keywords: qsTr("volume mute speakers headphones output effects alerts notification beep") },
        { id: "energy", label: qsTr("Energy"), glyph: Icons.batteryHigh,
          keywords: qsTr("battery power brightness screen off sleep suspend idle inactive lock charge capacity") },
        { id: "keyboard", label: qsTr("Keyboard"), glyph: Icons.keyboard,
          keywords: qsTr("layout language input source caps lock repeat typing shortcut") },
        { id: "language", label: qsTr("Language"), glyph: Icons.globe,
          keywords: qsTr("language translation locale region english portuguese") },
        { id: "mouse", label: qsTr("Mouse & Touchpad"), glyph: Icons.mouse,
          keywords: qsTr("pointer cursor speed scroll natural tap click trackpad left-handed") },
        { id: "apps", label: qsTr("Default Apps"), glyph: Icons.squaresFour,
          keywords: qsTr("browser web mail terminal files text editor pictures images photos video music pdf open with") },
        { id: "datetime", label: qsTr("Date & Time"), glyph: Icons.clock,
          keywords: qsTr("time zone clock ntp automatic date city") },
        { id: "updates", label: qsTr("Updates"), glyph: Icons.arrowsClockwise,
          keywords: qsTr("update upgrade pkg packages freebsd version boot environment bectl rollback restore") },
        { id: "about", label: qsTr("About"), glyph: Icons.info,
          keywords: qsTr("version freebsd computer name rename host processor memory graphics storage disk") },
        { id: "freebsd", label: qsTr("FreeBSD"), glyph: Icons.heart,
          keywords: qsTr("freebsd foundation donate donation support handbook forums help community") }
    ]

    // Pages that are part of another: the id opens that page, at the part
    // (AppearancePage's anchor). "wallpaper" was a page of its own, and
    // freesbee-settings wallpaper (the desktop's Change Wallpaper…) opens it.
    readonly property var parts: ({ wallpaper: "appearance" })
    property string anchor: SettingsSystem.startPage in parts ? SettingsSystem.startPage : ""
    property string current: parts[SettingsSystem.startPage] ?? (SettingsSystem.startPage || sections[0].id)
    readonly property var currentSection: sections.find(s => s.id === current) ?? sections[0]
    readonly property string title: currentSection.label

    readonly property var shown: {
        const q = search.text.trim().toLowerCase()
        if (q === "")
            return sections
        return sections.filter(s => (s.label + " " + s.keywords).toLowerCase().indexOf(q) >= 0)
    }

    function focusSearch() {
        search.forceActiveFocus()
        search.selectAll()
    }

    function show(id) {
        anchor = id in parts ? id : ""
        const section = parts[id] ?? id
        if (sections.some(s => s.id === section))
            current = section
    }
    // Opened again ("Change Wallpaper…", Wi-Fi in quick settings): that page.
    Connections {
        target: AppInstance
        function onOpened(request) {
            const page = request.map(a => a.toLowerCase()).find(a => a in root.parts || root.sections.some(s => s.id === a))
            if (page !== undefined) {
                search.text = ""
                root.show(page)
            }
        }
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
                size: FreesbeeTheme.iconSm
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
    Component { id: desktopPage; DesktopPage {} }
    Component { id: displaysPage; DisplaysPage {} }
    Component { id: keyboardPage; KeyboardPage {} }
    Component { id: languagePage; LanguagePage {} }
    Component { id: mousePage; PointerPage {} }
    Component { id: appsPage; DefaultAppsPage {} }
    Component { id: wifiPage; WifiPage {} }
    Component { id: networkPage; NetworkPage {} }
    Component { id: dateTimePage; DateTimePage {} }
    Component { id: soundPage; SoundPage {} }
    Component { id: energyPage; EnergyPage {} }
    Component { id: updatesPage; UpdatesPage {} }
    Component { id: freebsdPage; FreeBSDPage {} }
    Component { id: aboutPage; AboutPage {} }

    Loader {
        id: page
        anchors { left: sidebar.right; right: parent.right; top: parent.top; bottom: parent.bottom }
        sourceComponent: ({ appearance: appearancePage,
                            desktop: desktopPage, displays: displaysPage, keyboard: keyboardPage, language: languagePage,
                            mouse: mousePage, apps: appsPage, datetime: dateTimePage, wifi: wifiPage, network: networkPage, sound: soundPage, energy: energyPage, updates: updatesPage, freebsd: freebsdPage, about: aboutPage })[root.currentSection.id]
    }

    // The part asked for, for a page that has one (AppearancePage).
    Binding {
        target: page.item
        property: "anchor"
        value: root.anchor
        when: page.item !== null && page.item.hasOwnProperty("anchor")
    }
}
