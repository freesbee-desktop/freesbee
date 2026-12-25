import QtQuick
import QtQuick.Controls.Basic as QQC
import Freesbee.UI
import Freesbee.Settings
import Freesbee.Helper

// Renames the computer (its host name), through the system helper.
QQC.Popup {
    id: sheet

    // The helper's rule (RFC 1123): letters, digits and hyphens, in parts
    // separated by dots; no part starts or ends with a hyphen.
    readonly property bool valid: /^(?=.{1,253}$)[A-Za-z0-9]([A-Za-z0-9-]{0,61}[A-Za-z0-9])?(\.[A-Za-z0-9]([A-Za-z0-9-]{0,61}[A-Za-z0-9])?)*$/.test(name.text)

    function submit() {
        if (!sheet.valid || SystemHelper.busy)
            return
        if (name.text !== SettingsSystem.hostName)
            SystemHelper.run("hostname.set", { name: name.text })
        sheet.close()
    }

    parent: QQC.Overlay.overlay
    anchors.centerIn: parent
    width: 360
    modal: true
    dim: true
    padding: Theme.sp5
    closePolicy: QQC.Popup.CloseOnEscape

    onOpened: {
        name.text = SettingsSystem.hostName
        name.selectAll()
        name.forceActiveFocus()
    }

    background: Rectangle {
        color: Theme.surface
        radius: Theme.radiusLg
        border.color: Theme.border
    }

    QQC.Overlay.modal: Rectangle { color: Theme.overlay }

    contentItem: Column {
        spacing: Theme.sp3

        Text {
            width: parent.width
            text: qsTr("Rename This Computer")
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textBase
            font.weight: Font.DemiBold
        }
        Text {
            width: parent.width
            text: qsTr("Other computers on the network see this name.")
            wrapMode: Text.Wrap
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
        }
        Input {
            id: name
            width: parent.width
            maximumLength: 253
            errorText: name.text !== "" && !sheet.valid ? qsTr("Use letters, numbers and hyphens (-), with no spaces.") : ""
            Accessible.name: qsTr("Computer name")
            Keys.onReturnPressed: sheet.submit()
            Keys.onEnterPressed: sheet.submit()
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
                text: qsTr("Rename")
                size: Button.Size.Sm
                enabled: sheet.valid
                onClicked: sheet.submit()
            }
        }
    }
}
