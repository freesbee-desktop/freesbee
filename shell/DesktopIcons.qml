import QtQuick
import Freesbee.UI

// The shortcuts on the desktop, in a column at the top left.
// TODO: let the user choose them (Settings → Desktop).
Column {
    id: root

    property bool onLight: false      // dark labels for light backgrounds

    // Double-click on a shortcut; command is the program it opens, or ""
    // when there is nothing to open yet.
    signal activated(string command)

    spacing: 14

    Repeater {
        model: [
            { name: qsTr("Home"),      icon: Icons.house,          tint: Apps.tints.blue,   command: "pcmanfm-qt" },
            { name: qsTr("Documents"), icon: Icons.fileText,       tint: Apps.tints.amber,  command: "" },
            { name: qsTr("Terminal"),  icon: Icons.terminalWindow, tint: Apps.tints.slate,  command: "foot" },
            { name: qsTr("Packages"),  icon: Icons.cube,           tint: Apps.tints.teal,   command: "freesbee-packages" },
            { name: qsTr("Settings"),  icon: Icons.gear,           tint: Apps.tints.violet, command: "freesbee-settings" },
            { name: qsTr("Trash"),     icon: Icons.trash,          tint: Apps.tints.gray,   command: "" }
        ]

        delegate: DesktopIcon {
            required property var modelData
            name: modelData.name
            icon: modelData.icon
            tint: modelData.tint
            onLight: root.onLight
            onActivated: root.activated(modelData.command)
        }
    }
}
