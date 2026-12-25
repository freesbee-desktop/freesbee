import QtQuick
import QtQuick.Window
import Freesbee.UI

// A small window that asks for a name: New Folder… and New Text File… on
// the desktop. A window of its own (an ordinary toplevel the compositor
// focuses), because the desktop sits on the background layer and gets no
// keyboard.
Window {
    id: win

    property string heading: ""
    property string defaultName: ""
    property string actionText: qsTr("Create")
    signal accepted(string name)

    // Asks: shows the window with the name selected up to its extension.
    function ask(headingText, name) {
        win.heading = headingText
        win.defaultName = name
        field.text = name
        win.show()
        win.raise()
        win.requestActivate()
        field.forceActiveFocus()
        const dot = name.lastIndexOf(".")
        field.select(0, dot > 0 ? dot : name.length)
    }

    function accept() {
        const name = field.text.trim()
        if (name === "" || name.indexOf("/") >= 0 || name === "." || name === "..")
            return
        win.close()
        win.accepted(name)
    }

    // A fixed size, from the content (not from width and height, which the
    // compositor may change: that would loop).
    readonly property int _w: 360
    readonly property int _h: column.implicitHeight + Theme.sp5 * 2
    width: _w
    height: _h
    minimumWidth: _w
    maximumWidth: _w
    minimumHeight: _h
    maximumHeight: _h
    title: win.heading
    flags: Qt.Dialog
    color: Theme.surface

    Column {
        id: column

        anchors { left: parent.left; right: parent.right; top: parent.top; margins: Theme.sp5 }
        spacing: Theme.sp3

        Text {
            text: win.heading
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textBase
            font.weight: Font.DemiBold
        }

        Input {
            id: field
            width: parent.width
            Keys.onReturnPressed: win.accept()
            Keys.onEnterPressed: win.accept()
            Keys.onEscapePressed: win.close()
        }

        Row {
            anchors.right: parent.right
            spacing: Theme.sp2

            Button {
                text: qsTr("Cancel")
                variant: Button.Variant.Ghost
                size: Button.Size.Sm
                onClicked: win.close()
            }
            Button {
                text: win.actionText
                size: Button.Size.Sm
                enabled: field.text.trim() !== ""
                onClicked: win.accept()
            }
        }
    }
}
