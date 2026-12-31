pragma Singleton
import QtQuick
import Freesbee.UI

// The apps the shell knows about, for the app grid and the bottom bar.
// In freesbee-shell they are the installed apps (DesktopEntries, from the
// .desktop files). The desktop preview never scans, so there `all` is the
// fixed list below, which keeps its screenshots the same on every machine.
QtObject {
    id: apps

    readonly property var categories: [
        { id: "all",         name: qsTr("All") },
        { id: "internet",    name: qsTr("Internet") },
        { id: "development", name: qsTr("Development") },
        { id: "office",      name: qsTr("Office") },
        { id: "multimedia",  name: qsTr("Multimedia") },
        { id: "system",      name: qsTr("System") }
    ]

    // The preview's apps: Freesbee's own and the official apps with their
    // real icons (iconSource; icon only stands in until the image is
    // there), in the grid category their .desktop files give them;
    // third-party apps with generic stand-in art (standin-*.svg, plate:
    // true), since their real icons are their projects' and the preview
    // ships none.
    readonly property string _icons: "qrc:/qt/qml/Freesbee/Shell/preview-icons/"
    readonly property var sample: [
        { id: "browser",    name: qsTr("Browser"),        category: "internet",    icon: Icons.globe, iconSource: _icons + "standin-browser.svg", plate: true, command: "firefox" },
        { id: "mail",       name: qsTr("Mail"),           category: "internet",    icon: Icons.envelopeSimple, iconSource: _icons + "standin-mail.svg", plate: true, command: "thunderbird" },
        { id: "weather",    name: qsTr("Weather"),        category: "internet",    icon: Icons.cloudSun, iconSource: _icons + "freesbee-weather.svg",      command: "freesbee-weather" },
        { id: "code",       name: qsTr("Code Editor"),    category: "development", icon: Icons.code, iconSource: _icons + "standin-code.svg", plate: true, command: "code-oss" },
        { id: "text",       name: qsTr("Text Editor"),    category: "office",      icon: Icons.fileText, iconSource: _icons + "freesbee-text-editor.svg",  command: "freesbee-text-editor" },
        { id: "calculator", name: qsTr("Calculator"),     category: "office",      icon: Icons.calculator, iconSource: _icons + "freesbee-calculator.svg",   command: "freesbee-calculator" },
        { id: "screenshot", name: qsTr("Screenshot"),     category: "office",      icon: Icons.camera, iconSource: _icons + "freesbee-screenshot.svg",   command: "freesbee-screenshot" },
        { id: "help",       name: qsTr("Help"),           category: "office",      icon: Icons.question, iconSource: _icons + "freesbee-help.svg",         command: "freesbee-help" },
        { id: "video",      name: qsTr("Media Player"),   category: "multimedia",  icon: Icons.playCircle, iconSource: _icons + "standin-media.svg", plate: true, command: "vlc" },
        { id: "image",      name: qsTr("Image Editor"),   category: "multimedia",  icon: Icons.paintBrush, iconSource: _icons + "standin-image.svg", plate: true, command: "gimp" },
        { id: "files",      name: qsTr("Files"),          category: "system",      icon: Icons.folder, iconSource: _icons + "freesbee-filemanager.svg",  command: "freesbee-filemanager" },
        { id: "terminal",   name: qsTr("Terminal"),       category: "system",      icon: Icons.terminalWindow, iconSource: _icons + "freesbee-terminal.svg",     command: "freesbee-terminal" },
        { id: "monitor",    name: qsTr("System Monitor"), category: "system",      icon: Icons.pulse, iconSource: _icons + "freesbee-monitor.svg",      command: "freesbee-monitor" },
        { id: "packages",   name: qsTr("Packages"),       category: "system",      icon: Icons.cube, iconSource: _icons + "freesbee-packages.svg",     command: "freesbee-packages" },
        { id: "settings",   name: qsTr("Settings"),       category: "system",      icon: Icons.gear, iconSource: _icons + "freesbee-settings.svg",     command: "freesbee-settings" }
    ]

    // The glyph for installed apps without an icon file, by category: on the
    // quiet stand-in, or the navy tile for a Freesbee app (AppIcon).
    readonly property var fallbacks: ({
        internet:    Icons.globe,
        development: Icons.code,
        office:      Icons.fileText,
        multimedia:  Icons.image,
        system:      Icons.gear,
        "":          Icons.cube
    })

    readonly property var installed: DesktopEntries.apps.map(app => {
        return Object.assign({ icon: fallbacks[app.category] ?? fallbacks[""] }, app)
    })

    readonly property var preview: sample.map(app => Object.assign({ plate: !app.iconSource, square: false }, app))

    readonly property var all: installed.length > 0 ? installed : preview

    // The entry for a window's app id: by .desktop file id, then by
    // StartupWMClass, ignoring case; an app without a .desktop file gets a
    // plain entry named after its app id.
    function forWindow(appId) {
        const id = appId.toLowerCase()
        return all.find(app => app.id.toLowerCase() === id)
            ?? all.find(app => (app.wmClass ?? "").toLowerCase() === id)
            ?? { id: appId, name: appId, icon: fallbacks[""], plate: true, square: false }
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
