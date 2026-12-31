import QtQuick
import Freesbee.UI

// A rounded box of rows (SettingRow), with an optional heading above and a
// note below, as in macOS System Settings. The heading is a step between the
// page's title (textXl) and the rows' labels (textSm): textBase.
Column {
    id: group

    property string heading: ""
    property string note: ""
    default property alias rows: box.data

    width: parent ? parent.width : 0
    spacing: Theme.sp2

    Text {
        visible: group.heading !== ""
        text: group.heading
        leftPadding: Theme.sp1
        color: Theme.textPrimary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.textBase
        font.weight: Font.DemiBold
    }

    Rectangle {
        width: parent.width
        height: box.implicitHeight
        radius: Theme.radiusMd
        color: Theme.surface
        border.color: Theme.border
        border.width: 1

        Column {
            id: box
            width: parent.width
        }
    }

    Text {
        visible: group.note !== ""
        width: parent.width
        text: group.note
        leftPadding: Theme.sp1
        rightPadding: Theme.sp1
        wrapMode: Text.Wrap
        color: Theme.textSecondary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.textXs
    }
}
