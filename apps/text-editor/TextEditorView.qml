import QtQuick
import QtQuick.Layouts
import Freesbee.UI

// The text editor: document tabs, the text and a status bar. The app's menus
// (File, Edit, View, Help) are not drawn here: freesbee shows them in the top
// bar, so `menus` is handed to the shell instead.
// TODO: open and save files; for now the documents are samples.
Item {
    id: root

    // One entry per open tab.
    property var documents: [
        {
            name: "notes.md",
            path: "~/Documents/notes.md",
            syntax: qsTr("Markdown"),
            modified: true,
            readOnly: false,
            text: "# freesbee: ideas\n\n"
                + "## Shell\n"
                + "- Top bar with the focused app's menus\n"
                + "- Bottom bar: Apps, open apps, workspaces\n"
                + "- Windows only minimize and close\n\n"
                + "## FreeBSD integration\n"
                + "- Automatic boot environment before every update\n"
                + "- Services panel on top of sysrc\n"
                + "- Jails to isolate apps\n\n"
                + "## Look\n"
                + "- Light mode by default: off-white and navy\n"
                + "- Dark mode: navy and honey\n"
                + "- Inter for the interface, JetBrains Mono for code\n"
        },
        {
            name: "rc.conf",
            path: "/etc/rc.conf",
            syntax: qsTr("Shell"),
            modified: false,
            readOnly: true,
            text: "hostname=\"freesbee\"\n"
                + "zfs_enable=\"YES\"\n"
                + "kld_list=\"i915kms\"\n"
                + "seatd_enable=\"YES\"\n"
                + "ntpd_enable=\"YES\"\n"
                + "powerd_enable=\"YES\"\n"
                + "sshd_enable=\"NO\"\n"
        }
    ]

    readonly property var current: documents[tabs.currentIndex]
    readonly property var editor: editors.itemAt(tabs.currentIndex)

    // Window title, as labwc would show it.
    readonly property string title: current.name + " — " + qsTr("Text Editor")

    // The app's menus, in Mahina MenuBar's format; the top bar shows them.
    readonly property var menus: [
        { label: qsTr("File"), items: [
            { label: qsTr("New"),          shortcut: "Ctrl+N" },
            { label: qsTr("Open…"),        shortcut: "Ctrl+O" },
            { separator: true },
            { label: qsTr("Save"),         shortcut: "Ctrl+S" },
            { label: qsTr("Save As…"),     shortcut: "Ctrl+Shift+S" },
            { separator: true },
            { label: qsTr("Close Tab"),    shortcut: "Ctrl+W" }
        ]},
        { label: qsTr("Edit"), items: [
            { label: qsTr("Undo"),         shortcut: "Ctrl+Z" },
            { label: qsTr("Redo"),         shortcut: "Ctrl+Shift+Z" },
            { separator: true },
            { label: qsTr("Cut"),          shortcut: "Ctrl+X" },
            { label: qsTr("Copy"),         shortcut: "Ctrl+C" },
            { label: qsTr("Paste"),        shortcut: "Ctrl+V" },
            { label: qsTr("Select All"),   shortcut: "Ctrl+A" },
            { separator: true },
            { label: qsTr("Find…"),        shortcut: "Ctrl+F",
              action: function() { root.editor.openFind() } },
            { label: qsTr("Replace…"),     shortcut: "Ctrl+H",
              action: function() { root.editor.openReplace() } }
        ]},
        { label: qsTr("View"), items: [
            { label: qsTr("Line Numbers") },
            { label: qsTr("Word Wrap") },
            { separator: true },
            { label: qsTr("Zoom In"),      shortcut: "Ctrl++" },
            { label: qsTr("Zoom Out"),     shortcut: "Ctrl+-" }
        ]},
        { label: qsTr("Help"), items: [
            { label: qsTr("About Text Editor") }
        ]}
    ]

    function lineAndColumn(text, position) {
        const before = text.slice(0, position)
        const line = before.split("\n").length
        return { line: line, column: position - before.lastIndexOf("\n") }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Tabs {
            id: tabs

            Layout.fillWidth: true
            Layout.fillHeight: true
            variant: "card"
            // A dot after the name marks unsaved changes.
            model: root.documents.map(d => d.modified ? d.name + "  •" : d.name)

            Repeater {
                id: editors

                model: root.documents

                delegate: CodeEditor {
                    required property var modelData

                    code: modelData.text
                    readOnly: modelData.readOnly
                    framed: false
                    lineNumbers: true
                    highlightCurrentLine: true
                    lineHeight: 1.5
                    fontSize: 14
                    tabWidth: 2
                }
            }
        }

        StatusBar {
            Layout.fillWidth: true

            // TODO: count from the edited text once files are opened for real.
            readonly property var position: root.editor
                ? root.lineAndColumn(root.current.text, root.editor.cursorPosition)
                : ({ line: 1, column: 1 })

            leftItems: [
                { text: root.current.path, clickable: false },
                ...(root.current.readOnly
                    ? [{ icon: Icons.lock, text: qsTr("Read-only"), clickable: false }]
                    : [])
            ]
            rightItems: [
                { text: qsTr("Ln %1, Col %2").arg(position.line).arg(position.column) },
                { text: root.current.syntax },
                { text: "UTF-8" },
                { text: "LF" },
                { text: qsTr("Spaces: %1").arg(2) }
            ]
        }
    }
}
