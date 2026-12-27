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
        gray:   "#56626F",
        navy:   "#1B3552"  // the official apps' tile
    })

    readonly property var categories: [
        { id: "all",         name: qsTr("All") },
        { id: "internet",    name: qsTr("Internet") },
        { id: "development", name: qsTr("Development") },
        { id: "office",      name: qsTr("Office") },
        { id: "multimedia",  name: qsTr("Multimedia") },
        { id: "system",      name: qsTr("System") }
    ]

    // The preview's apps: Freesbee's own and the official apps with their
    // real icons (iconSource; icon and tint only stand in if the image fails), in the grid category their .desktop files give
    // them; third-party apps as a Phosphor glyph on a tile in tint.
    readonly property string _icons: "qrc:/qt/qml/Freesbee/Shell/preview-icons/"
    readonly property var sample: [
        { id: "browser",    name: qsTr("Browser"),        category: "internet",    icon: Icons.globe,          tint: tints.blue,   command: "firefox" },
        { id: "mail",       name: qsTr("Mail"),           category: "internet",    icon: Icons.envelopeSimple, tint: tints.teal,   command: "thunderbird" },
        { id: "weather",    name: qsTr("Weather"),        category: "internet",    icon: Icons.cloudSun, tint: tints.navy, iconSource: _icons + "freesbee-weather.svg",      command: "freesbee-weather" },
        { id: "code",       name: qsTr("Code Editor"),    category: "development", icon: Icons.code,           tint: tints.violet, command: "code-oss" },
        { id: "text",       name: qsTr("Text Editor"),    category: "office",      icon: Icons.fileText, tint: tints.navy, iconSource: _icons + "freesbee-text-editor.svg",  command: "freesbee-text-editor" },
        { id: "calculator", name: qsTr("Calculator"),     category: "office",      icon: Icons.calculator, tint: tints.navy, iconSource: _icons + "freesbee-calculator.svg",   command: "freesbee-calculator" },
        { id: "screenshot", name: qsTr("Screenshot"),     category: "office",      icon: Icons.camera, tint: tints.navy, iconSource: _icons + "freesbee-screenshot.svg",   command: "freesbee-screenshot" },
        { id: "help",       name: qsTr("Help"),           category: "office",      icon: Icons.question, tint: tints.navy, iconSource: _icons + "freesbee-help.svg",         command: "freesbee-help" },
        { id: "video",      name: qsTr("Media Player"),   category: "multimedia",  icon: Icons.playCircle,     tint: tints.coral,  command: "vlc" },
        { id: "image",      name: qsTr("Image Editor"),   category: "multimedia",  icon: Icons.paintBrush,     tint: tints.green,  command: "gimp" },
        { id: "files",      name: qsTr("Files"),          category: "system",      icon: Icons.folder, tint: tints.navy, iconSource: _icons + "freesbee-filemanager.svg",  command: "freesbee-filemanager" },
        { id: "terminal",   name: qsTr("Terminal"),       category: "system",      icon: Icons.terminalWindow, tint: tints.navy, iconSource: _icons + "freesbee-terminal.svg",     command: "freesbee-terminal" },
        { id: "monitor",    name: qsTr("System Monitor"), category: "system",      icon: Icons.pulse, tint: tints.navy, iconSource: _icons + "freesbee-monitor.svg",      command: "freesbee-monitor" },
        { id: "packages",   name: qsTr("Packages"),       category: "system",      icon: Icons.cube, tint: tints.navy, iconSource: _icons + "freesbee-packages.svg",     command: "freesbee-packages" },
        { id: "settings",   name: qsTr("Settings"),       category: "system",      icon: Icons.gear, tint: tints.navy, iconSource: _icons + "freesbee-settings.svg",     command: "freesbee-settings" }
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
