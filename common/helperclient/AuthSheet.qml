import QtQuick
import QtQuick.Controls.Basic as QQC
import Freesbee.UI

// Asks for the user's password when the system helper wants it for a change
// (SystemHelper.authNeeded). An app puts one on each page that changes the
// system; the helper checks the password itself, through PAM, and remembers
// it for 15 minutes.
QQC.Popup {
    id: sheet

    property string error: ""
    // Who asks: "Settings wants to change the system".
    property string appName: Qt.application.displayName

    parent: QQC.Overlay.overlay
    anchors.centerIn: parent
    width: 360
    modal: true
    dim: true
    padding: Theme.sp5
    closePolicy: QQC.Popup.CloseOnEscape

    function submit() {
        if (password.text === "" || SystemHelper.busy)
            return
        sheet.error = ""
        SystemHelper.authenticate(password.text)
        password.text = ""
    }

    Connections {
        target: SystemHelper
        function onAuthNeeded() {
            sheet.error = ""
            sheet.open()
        }
        function onAuthFailed(error) {
            sheet.error = error
            password.forceActiveFocus()
        }
        // Closes once the password is taken, not when the change is done:
        // an update can take many minutes.
        function onAuthorized() {
            if (sheet.opened)
                sheet.close()
        }
        function onFinished() {
            if (sheet.opened && !SystemHelper.busy)
                sheet.close()
        }
    }

    onOpened: password.forceActiveFocus()
    // Escape or Cancel: drop the change that was waiting.
    onClosed: {
        password.text = ""
        SystemHelper.cancelAuth()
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
            name: Icons.lockSimple
            size: 28
            color: Theme.textSecondary
        }
        Text {
            width: parent.width
            text: qsTr("%1 wants to change the system").arg(sheet.appName)
            wrapMode: Text.Wrap
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textBase
            font.weight: Font.DemiBold
        }
        Text {
            width: parent.width
            text: qsTr("Enter your password to allow this.")
            wrapMode: Text.Wrap
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
        }
        Input {
            id: password
            width: parent.width
            echoMode: TextInput.Password
            placeholderText: qsTr("Password")
            errorText: sheet.error
            enabled: !SystemHelper.busy
            Accessible.name: qsTr("Password")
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
                text: qsTr("Allow")
                size: Button.Size.Sm
                enabled: password.text !== "" && !SystemHelper.busy
                onClicked: sheet.submit()
            }
        }
    }
}
