pragma Singleton
import QtQuick
import Freesbee.UI

// The apps the shell knows about, for the app grid and the bottom bar.
// In freesbee-shell they are the installed apps (DesktopEntries, from the
// .desktop files). The desktop preview never scans, so there `all` is the
// fixed list below, which keeps its screenshots the same on every machine.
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

    // The preview's apps. icon is a Phosphor glyph drawn on a tile in tint.
    readonly property var sample: [
        { id: "browser",    name: qsTr("Browser"),           category: "internet",    icon: Icons.globe,          tint: tints.blue,   command: "firefox" },
        { id: "mail",       name: qsTr("Mail"),              category: "internet",    icon: Icons.envelopeSimple, tint: tints.teal,   command: "thunderbird" },
        { id: "terminal",   name: qsTr("Terminal"),          category: "development", icon: Icons.terminalWindow, tint: tints.slate,  command: "foot" },
        { id: "code",       name: qsTr("Code Editor"),       category: "development", icon: Icons.code,           tint: tints.violet, command: "code-oss" },
        { id: "text",       name: qsTr("Text Editor"),       category: "office",      icon: Icons.fileText,       tint: tints.amber,  command: "freesbee-text-editor" },
        { id: "calendar",   name: qsTr("Calendar"),          category: "office",      icon: Icons.calendarBlank,  tint: tints.coral,  command: "freesbee-calendar" },
        { id: "calculator", name: qsTr("Calculator"),        category: "office",      icon: Icons.calculator,     tint: tints.slate,  command: "freesbee-calculator" },
        { id: "music",      name: qsTr("Music"),             category: "multimedia",  icon: Icons.musicNotes,     tint: tints.pink,   command: "freesbee-music" },
        { id: "photos",     name: qsTr("Photos"),            category: "multimedia",  icon: Icons.image,          tint: tints.green,  command: "freesbee-photos" },
        { id: "screenshot", name: qsTr("Screenshot"),        category: "multimedia",  icon: Icons.camera,         tint: tints.teal,   command: "freesbee-screenshot" },
        { id: "files",      name: qsTr("Files"),             category: "system",      icon: Icons.folder,         tint: tints.blue,   command: "freesbee-filemanager" },
        { id: "settings",   name: qsTr("Settings"),          category: "system",      icon: Icons.gear,           tint: tints.gray,   command: "freesbee-settings" },
        { id: "packages",   name: qsTr("Packages"),          category: "system",      icon: Icons.cube,           tint: tints.amber,  command: "freesbee-packages" },
        { id: "bootenvs",   name: qsTr("Boot Environments"), category: "system",      icon: Icons.stack,          tint: tints.violet, command: "freesbee-bootenvs" },
        { id: "jails",      name: qsTr("Jails"),             category: "system",      icon: Icons.shieldCheck,    tint: tints.green,  command: "freesbee-jails" },
        { id: "disks",      name: qsTr("ZFS Disks"),         category: "system",      icon: Icons.hardDrives,     tint: tints.coral,  command: "freesbee-disks" },
        { id: "monitor",    name: qsTr("System Monitor"),    category: "system",      icon: Icons.pulse,          tint: tints.pink,   command: "freesbee-monitor" }
    ]

    // Glyph and tint for installed apps without an icon file, by category.
    readonly property var fallbacks: ({
        internet:    { icon: Icons.globe,    tint: tints.blue },
        development: { icon: Icons.code,     tint: tints.violet },
        office:      { icon: Icons.fileText, tint: tints.amber },
        multimedia:  { icon: Icons.image,    tint: tints.pink },
        system:      { icon: Icons.gear,     tint: tints.gray },
        "":          { icon: Icons.cube,     tint: tints.slate }
    })

    readonly property var installed: DesktopEntries.apps.map(app => {
        const look = fallbacks[app.category] ?? fallbacks[""]
        return Object.assign({ icon: look.icon, tint: look.tint }, app)
    })

    readonly property var all: installed.length > 0 ? installed : sample

    // The entry for a window's app id: by .desktop file id, then by
    // StartupWMClass, ignoring case; an app without a .desktop file gets a
    // plain entry named after its app id.
    function forWindow(appId) {
        const id = appId.toLowerCase()
        return all.find(app => app.id.toLowerCase() === id)
            ?? all.find(app => (app.wmClass ?? "").toLowerCase() === id)
            ?? { id: appId, name: appId, icon: fallbacks[""].icon, tint: fallbacks[""].tint }
    }

    function byId(id) {
        return all.find(app => app.id === id)
    }

    function filtered(category, query) {
        const q = query.trim().toLowerCase()
        const matches = app => app.name.toLowerCase().includes(q)
            || (app.keywords ?? []).some(k => k.toLowerCase().includes(q))
        return all.filter(app => (category === "all" || app.category === category)
                                 && (q === "" || matches(app)))
    }

    // Starts an app: its argument list when it came from a .desktop file,
    // otherwise its command line.
    function launch(app) {
        if (app.argv)
            System.run(app.argv)
        else
            System.launch(app.command)
    }
}
