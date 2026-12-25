import QtQuick
import Freesbee.UI

FreesbeeWindow {
    id: window

    property bool closing: false

    width: 860
    height: 620
    minimumWidth: 420
    minimumHeight: 300
    visible: true
    title: view.title
    menus: view.menus
    helpPage: "text-editor"
    appName: qsTr("Text Editor")

    // Unsaved changes ask first; the view says when the window may go.
    onClosing: close => {
        if (!window.closing && !view.requestClose())
            close.accepted = false
    }

    TextEditorView {
        id: view
        anchors.fill: parent
        focus: true
        Component.onCompleted: start(TextFiles.startFiles)
        onCloseRequested: {
            window.closing = true
            window.close()
        }
    }
}
