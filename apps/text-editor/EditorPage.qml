import QtQuick
import Freesbee.UI

// One open document: its text (Mahina's CodeEditor) and what the editor
// knows about its file: path ("" until saved), encoding, line ends, whether
// it has unsaved changes. A bar on top says when the file changed on disk.
Item {
    id: page

    property string path: ""
    property string untitledName: qsTr("Untitled")
    property string encoding: "UTF-8"
    property string lineEnding: "LF"
    property bool bom: false
    property bool readOnly: false
    property real mtime: -1
    property bool dirty: false
    // The file changed on disk while this had unsaved changes.
    property bool changedOnDisk: false

    property alias editor: editor
    property alias wordWrap: editor.wordWrap
    property alias lineNumbers: editor.lineNumbers
    property alias fontSize: editor.fontSize

    readonly property string name: path !== "" ? TextFiles.fileName(path) : untitledName
    readonly property string language: TextFiles.language(path !== "" ? path : untitledName)
    // The syntax the text is colored as: picked in the toolbar, else the
    // file's language.
    property string syntaxOverride: ""
    readonly property string syntax: syntaxOverride !== "" ? syntaxOverride : language
    // Where the status bar says a sample document is (the desktop preview).
    property string samplePath: ""
    readonly property bool untouched: path === "" && !dirty && editor.code === ""

    property bool _loading: false

    // Reads path into the editor. Returns "" or why it failed.
    function load(filePath) {
        const r = TextFiles.read(filePath)
        if (!r.ok)
            return r.error
        page._loading = true
        editor.code = r.text
        page._loading = false
        page.path = filePath
        page.encoding = r.encoding
        page.lineEnding = r.lineEnding
        page.bom = r.bom
        page.readOnly = r.readOnly
        page.mtime = r.mtime
        page.dirty = false
        page.changedOnDisk = false
        return ""
    }

    // Shows sample text (the desktop preview).
    function showSample(name, shownPath, text, readOnly) {
        page.samplePath = shownPath
        page._loading = true
        editor.code = text
        page._loading = false
        page.untitledName = name
        page.readOnly = readOnly
    }

    // Writes the text to filePath. Returns "" or why it failed.
    function save(filePath) {
        const error = TextFiles.write(filePath, editor.code, page.encoding, page.lineEnding, page.bom)
        if (error !== "")
            return error
        page.path = filePath
        page.mtime = TextFiles.mtime(filePath)
        page.readOnly = false
        page.dirty = false
        page.changedOnDisk = false
        return ""
    }

    // Called when the file changed on disk: reloaded at once when nothing
    // here is unsaved, else the bar asks.
    function diskChanged() {
        if (page.path === "" || TextFiles.mtime(page.path) === page.mtime)
            return   // our own save
        if (!TextFiles.exists(page.path)) {
            page.dirty = true    // gone: what is here is the only copy now
            return
        }
        if (!page.dirty) {
            const at = editor.cursorPosition
            page.load(page.path)
            editor.goToPosition(Math.min(at, editor.code.length))
        } else {
            page.changedOnDisk = true
        }
    }

    Rectangle {
        id: diskBar
        visible: page.changedOnDisk
        anchors { left: parent.left; right: parent.right; top: parent.top }
        height: visible ? 40 : 0
        color: Theme.warningSubtle

        Text {
            anchors { left: parent.left; leftMargin: Theme.sp4; verticalCenter: parent.verticalCenter }
            text: qsTr("“%1” changed on disk.").arg(page.name)
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
        }
        Row {
            anchors { right: parent.right; rightMargin: Theme.sp3; verticalCenter: parent.verticalCenter }
            spacing: Theme.sp2
            Button {
                text: qsTr("Keep Mine")
                variant: Button.Variant.Ghost
                size: Button.Size.Sm
                onClicked: {
                    page.changedOnDisk = false
                    page.mtime = TextFiles.mtime(page.path)
                }
            }
            Button {
                text: qsTr("Reload")
                variant: Button.Variant.Outlined
                size: Button.Size.Sm
                onClicked: page.load(page.path)
            }
        }
        Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.border }
    }

    CodeEditor {
        id: editor

        anchors { left: parent.left; right: parent.right; top: diskBar.bottom; bottom: parent.bottom }
        framed: false
        readOnly: page.readOnly
        highlightCurrentLine: true
        placeholderText: ""
        tabWidth: 4
        focus: true
        onCodeChanged: if (!page._loading) page.dirty = true
    }

    SyntaxHighlighter {
        document: editor.textDocument
        language: TextFiles.highlighterKey(page.syntax)
        darkMode: Theme.dark
    }
}
