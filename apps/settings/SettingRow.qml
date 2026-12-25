import QtQuick
import Freesbee.UI

// One row in a SettingsGroup: a label (and an optional description) on the
// left, its control on the right. Rows after the first draw a hairline above.
Item {
    id: row

    property string label: ""
    property string description: ""
    // The value as text, for read-only rows (About); selectable.
    property string value: ""
    default property alias control: trailing.data

    // The first one shown (a Repeater, or hidden rows, may come before it).
    readonly property bool first: y <= 0

    width: parent ? parent.width : 0
    implicitHeight: Math.max(44, texts.implicitHeight + Theme.sp3 * 2, trailing.implicitHeight + Theme.sp2 * 2)
    height: implicitHeight

    Rectangle {
        visible: !row.first
        anchors { left: parent.left; right: parent.right; top: parent.top; leftMargin: Theme.sp4; rightMargin: Theme.sp4 }
        height: 1
        color: Theme.border
    }

    Column {
        id: texts
        anchors { left: parent.left; leftMargin: Theme.sp4; verticalCenter: parent.verticalCenter }
        width: Math.max(0, parent.width - Theme.sp4 * 2 - Math.max(trailing.implicitWidth, valueText.visible ? valueText.implicitWidth : 0) - Theme.sp4)
        spacing: 2

        Text {
            width: parent.width
            text: row.label
            elide: Text.ElideRight
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
        }
        Text {
            visible: row.description !== ""
            width: parent.width
            text: row.description
            wrapMode: Text.Wrap
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textXs
        }
    }

    TextEdit {
        id: valueText
        visible: row.value !== ""
        anchors { right: parent.right; rightMargin: Theme.sp4; verticalCenter: parent.verticalCenter }
        width: Math.min(implicitWidth, row.width * 0.62)
        horizontalAlignment: Text.AlignRight
        text: row.value
        readOnly: true
        selectByMouse: true
        wrapMode: TextEdit.Wrap
        color: Theme.textSecondary
        selectionColor: Theme.primary
        selectedTextColor: Theme.textOnPrimary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.textSm
    }

    Row {
        id: trailing
        anchors { right: parent.right; rightMargin: Theme.sp4; verticalCenter: parent.verticalCenter }
        spacing: Theme.sp2
    }
}
