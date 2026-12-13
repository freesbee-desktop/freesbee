pragma Singleton
import QtQuick
import Freesbee.UI

// The apps the shell knows about: app grid, bottom bar and desktop shortcuts.
// TODO: read the installed .desktop files (XDG) instead of this fixed list.
QtObject {
    id: apps

    readonly property var tints: ({
        blue:   "#2F6FDE",
        teal:   "#138A7E",
        amber:  "#B86E08",
        violet: "#6D4AD6",
        slate:  "#3D4B5C",
        green:  "#2E8540",
        pink:   "#C2417A",
        coral:  "#D9472F",
        gray:   "#56626F"
    })

    readonly property var categories: [
        { id: "all",         name: qsTr("All") },
        { id: "internet",    name: qsTr("Internet") },
        { id: "development", name: qsTr("Development") },
        { id: "office",      name: qsTr("Office") },
        { id: "multimedia",  name: qsTr("Multimedia") },
        { id: "system",      name: qsTr("System") }
    ]

    readonly property var all: [
        { id: "browser",    name: qsTr("Browser"),           category: "internet",    icon: Icons.globe,          tint: tints.blue,   command: "firefox" },
        { id: "mail",       name: qsTr("Mail"),              category: "internet",    icon: Icons.envelopeSimple, tint: tints.teal,   command: "thunderbird" },
        { id: "terminal",   name: qsTr("Terminal"),          category: "development", icon: Icons.terminalWindow, tint: tints.slate,  command: "foot" },
        { id: "code",       name: qsTr("Code Editor"),       category: "development", icon: Icons.code,           tint: tints.violet, command: "code-oss" },
        { id: "text",       name: qsTr("Text Editor"),       category: "office",      icon: Icons.fileText,       tint: tints.amber,  command: "freesbee-text" },
        { id: "calendar",   name: qsTr("Calendar"),          category: "office",      icon: Icons.calendarBlank,  tint: tints.coral,  command: "freesbee-calendar" },
        { id: "calculator", name: qsTr("Calculator"),        category: "office",      icon: Icons.calculator,     tint: tints.slate,  command: "freesbee-calculator" },
        { id: "music",      name: qsTr("Music"),             category: "multimedia",  icon: Icons.musicNotes,     tint: tints.pink,   command: "freesbee-music" },
        { id: "photos",     name: qsTr("Photos"),            category: "multimedia",  icon: Icons.image,          tint: tints.green,  command: "freesbee-photos" },
        { id: "screenshot", name: qsTr("Screenshot"),        category: "multimedia",  icon: Icons.camera,         tint: tints.teal,   command: "freesbee-screenshot" },
        { id: "files",      name: qsTr("Files"),             category: "system",      icon: Icons.folder,         tint: tints.blue,   command: "pcmanfm-qt" },
        { id: "settings",   name: qsTr("Settings"),          category: "system",      icon: Icons.gear,           tint: tints.gray,   command: "freesbee-settings" },
        { id: "packages",   name: qsTr("Packages"),          category: "system",      icon: Icons.cube,           tint: tints.amber,  command: "freesbee-packages" },
        { id: "bootenvs",   name: qsTr("Boot Environments"), category: "system",      icon: Icons.stack,          tint: tints.violet, command: "freesbee-bootenvs" },
        { id: "jails",      name: qsTr("Jails"),             category: "system",      icon: Icons.shieldCheck,    tint: tints.green,  command: "freesbee-jails" },
        { id: "disks",      name: qsTr("ZFS Disks"),         category: "system",      icon: Icons.hardDrives,     tint: tints.coral,  command: "freesbee-disks" },
        { id: "monitor",    name: qsTr("System Monitor"),    category: "system",      icon: Icons.pulse,          tint: tints.pink,   command: "freesbee-monitor" }
    ]

    function byId(id) {
        return all.find(app => app.id === id)
    }

    function filtered(category, query) {
        const q = query.trim().toLowerCase()
        return all.filter(app => (category === "all" || app.category === category)
                                 && (q === "" || app.name.toLowerCase().includes(q)))
    }
}
