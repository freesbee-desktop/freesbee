import QtQuick
import Freesbee.UI

// The shortcuts on the desktop, in a column at the top left.
// TODO: let the user choose them (Settings → Desktop).
Column {
    id: root

    property bool onLight: false      // dark labels for light backgrounds

    // Double-click on a shortcut; app is the Apps entry it opens, or
    // undefined when there is nothing to open yet.
    signal activated(var app)

    spacing: 14

    Repeater {
        model: [
            { name: qsTr("Home"),      icon: Icons.house,          tint: Apps.tints.blue,   app: "files" },
            { name: qsTr("Documents"), icon: Icons.fileText,       tint: Apps.tints.amber,  app: "" },
            { name: qsTr("Terminal"),  icon: Icons.terminalWindow, tint: Apps.tints.slate,  app: "terminal" },
            { name: qsTr("Packages"),  icon: Icons.cube,           tint: Apps.tints.teal,   app: "packages" },
            { name: qsTr("Settings"),  icon: Icons.gear,           tint: Apps.tints.violet, app: "settings" },
            { name: qsTr("Trash"),     icon: Icons.trash,          tint: Apps.tints.gray,   app: "" }
        ]

        delegate: DesktopIcon {
            required property var modelData
            name: modelData.name
            icon: modelData.icon
            tint: modelData.tint
            onLight: root.onLight
            onActivated: root.activated(modelData.app !== "" ? Apps.byId(modelData.app) : undefined)
        }
    }
}
