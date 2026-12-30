import QtQuick
import QtQuick.Controls.Basic as QQC
import Freesbee.UI

// Asks for a Wi-Fi network's password. The password goes to the system
// helper, which saves only the key derived from it.
QQC.Popup {
    id: sheet

    property string name: ""
    property string ssid: ""         // hex

    signal join(string ssid, string password)

    readonly property bool valid: password.text.length >= 8 && password.text.length <= 63

    function ask(ssid, name) {
        sheet.ssid = ssid
        sheet.name = name
        sheet.open()
    }

    function submit() {
        if (!sheet.valid)
            return
        sheet.join(sheet.ssid, password.text)
        sheet.close()
    }

    parent: QQC.Overlay.overlay
    anchors.centerIn: parent
    width: 360
    modal: true
    dim: true
    padding: Theme.sp5
    closePolicy: QQC.Popup.CloseOnEscape

    onOpened: password.forceActiveFocus()
    onClosed: {
        password.text = ""
        show.checked = false
    }

    background: Rectangle {
        color: Theme.surface
        radius: Theme.radiusLg
        border.color: Theme.border
    }

    QQC.Overlay.modal: Rectangle { color: Theme.overlay }

    contentItem: Column {
        spacing: Theme.sp3

        Icon {
            name: Icons.wifiHigh
            size: FreesbeeTheme.iconXl
            color: Theme.textSecondary
        }
        Text {
            width: parent.width
            text: qsTr("Join “%1”").arg(sheet.name)
            wrapMode: Text.Wrap
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textBase
            font.weight: Font.DemiBold
        }
        Text {
            width: parent.width
            text: qsTr("Enter the network's password.")
            wrapMode: Text.Wrap
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
        }
        Input {
            id: password
            width: parent.width
            echoMode: show.checked ? TextInput.Normal : TextInput.Password
            placeholderText: qsTr("Password")
            maximumLength: 63
            helper: password.text.length > 0 && password.text.length < 8 ? qsTr("At least 8 characters") : ""
            Accessible.name: qsTr("Password")
            Keys.onReturnPressed: sheet.submit()
            Keys.onEnterPressed: sheet.submit()
        }
        Checkbox {
            id: show
            text: qsTr("Show password")
        }
        Row {
            anchors.right: parent.right
            spacing: Theme.sp2

            Button {
                text: qsTr("Cancel")
                variant: Button.Variant.Outlined
                size: Button.Size.Sm
                onClicked: sheet.close()
            }
            Button {
                text: qsTr("Join")
                size: Button.Size.Sm
                enabled: sheet.valid
                onClicked: sheet.submit()
            }
        }
    }
}
