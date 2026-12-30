import QtQuick
import Freesbee.UI

// One Wi-Fi network in a list: signal, name, a lock when it has a password,
// and what is going on with it ("Connected", "Joining…"). Click to join.
Rectangle {
    id: row

    property string name: ""
    property int signal: -1          // 0..3; -1 when not in range
    property bool secure: false
    property bool supported: true
    property string status: ""       // shown under the name
    property bool busy: false
    property bool forgettable: false

    signal clicked()
    signal forgetClicked()

    // The top row of its group (whatever order Repeaters made the rows in).
    readonly property bool first: y <= 0

    readonly property bool clickable: signal >= 0 && supported && !busy

    width: parent ? parent.width : 0
    height: Math.max(44, texts.implicitHeight + Theme.sp2 * 2)
    radius: Theme.radiusMd
    color: hover.hovered && row.clickable ? Theme.hover : "transparent"

    Accessible.role: Accessible.Button
    Accessible.name: row.name + (row.status !== "" ? ", " + row.status : "")

    Rectangle {
        visible: !row.first
        anchors { left: parent.left; right: parent.right; top: parent.top; leftMargin: Theme.sp4; rightMargin: Theme.sp4 }
        height: 1
        color: Theme.border
    }

    Icon {
        id: bars
        anchors { left: parent.left; leftMargin: Theme.sp4; verticalCenter: parent.verticalCenter }
        name: row.signal >= 3 ? Icons.wifiHigh : row.signal === 2 ? Icons.wifiMedium
            : row.signal === 1 ? Icons.wifiLow : Icons.wifiNone
        size: FreesbeeTheme.iconSm
        color: row.signal >= 0 && row.supported ? Theme.textPrimary : Theme.textDisabled
    }

    Column {
        id: texts
        anchors { left: bars.right; leftMargin: Theme.sp3; right: trailing.left; rightMargin: Theme.sp3
                  verticalCenter: parent.verticalCenter }
        spacing: 2

        Text {
            width: parent.width
            text: row.name
            elide: Text.ElideRight
            color: row.signal >= 0 && row.supported ? Theme.textPrimary : Theme.textDisabled
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
        }
        Text {
            visible: text !== ""
            width: parent.width
            text: row.status
            elide: Text.ElideRight
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textXs
        }
    }

    Row {
        id: trailing
        anchors { right: parent.right; rightMargin: Theme.sp3; verticalCenter: parent.verticalCenter }
        spacing: Theme.sp2

        Spinner {
            visible: row.busy
            anchors.verticalCenter: parent.verticalCenter
            size: 16
        }
        Icon {
            visible: row.secure
            anchors.verticalCenter: parent.verticalCenter
            name: Icons.lockSimple
            size: FreesbeeTheme.iconSm
            color: Theme.textSecondary
        }
        Button {
            visible: row.forgettable
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Forget")
            variant: Button.Variant.Ghost
            size: Button.Size.Sm
            onClicked: row.forgetClicked()
        }
    }

    HoverHandler { id: hover; cursorShape: row.clickable ? Qt.PointingHandCursor : Qt.ArrowCursor }
    TapHandler {
        enabled: row.clickable
        onTapped: row.clicked()
    }
}
