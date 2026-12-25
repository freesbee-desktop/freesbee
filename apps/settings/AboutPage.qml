import QtQuick
import Freesbee.UI
import Freesbee.Settings
import Freesbee.Helper

// About: this computer and the software on it. The computer can be renamed,
// through the system helper (it asks for the password).
SettingsPage {
    id: page

    title: qsTr("About")

    property string error: ""

    Connections {
        target: SystemHelper
        function onFinished(op, ok, error) {
            if (op !== "hostname.set")
                return
            page.error = ok || error === qsTr("Cancelled.") ? "" : error
            SettingsSystem.refreshHostName()
        }
    }

    Column {
        width: parent.width
        spacing: Theme.sp2

        LogoMark {
            size: 56
            anchors.horizontalCenter: parent.horizontalCenter
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: SettingsSystem.hostName
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textLg
            font.weight: Font.DemiBold
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("Freesbee %1 on %2").arg(SettingsSystem.freesbeeVersion).arg(SettingsSystem.osName)
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
        }
    }

    SettingsGroup {
        heading: qsTr("Hardware")

        SettingRow { label: qsTr("Processor"); value: SettingsSystem.processor || "—" }
        SettingRow { label: qsTr("Memory"); value: SettingsSystem.memory || "—" }
        SettingRow { label: qsTr("Graphics"); value: SettingsSystem.graphics; visible: value !== "" }
        SettingRow {
            label: qsTr("Storage")
            description: SettingsSystem.storageName
            visible: SettingsSystem.storage !== ""

            Column {
                spacing: Theme.sp1
                Text {
                    anchors.right: parent.right
                    text: SettingsSystem.storage
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                }
                Rectangle {
                    anchors.right: parent.right
                    width: 160; height: 6; radius: 3
                    color: Theme.surfaceVariant
                    border.color: Theme.border
                    Rectangle {
                        width: parent.width * SettingsSystem.storageUsed
                        height: parent.height
                        radius: 3
                        color: SettingsSystem.storageUsed > 0.9 ? Theme.error : Theme.primary
                    }
                }
            }
        }
    }

    SettingsGroup {
        heading: qsTr("Software")

        SettingRow {
            label: qsTr("Computer name")
            description: page.error !== "" ? page.error : SettingsSystem.hostName

            Button {
                text: qsTr("Rename…")
                variant: Button.Variant.Outlined
                size: Button.Size.Sm
                enabled: SystemHelper.available && !SystemHelper.busy
                onClicked: renameSheet.open()
            }
        }
        SettingRow { label: qsTr("System"); value: SettingsSystem.osName }
        SettingRow { label: qsTr("Kernel"); value: SettingsSystem.kernel }
        SettingRow { label: qsTr("Freesbee"); value: SettingsSystem.freesbeeVersion }
        SettingRow { label: qsTr("Qt"); value: SettingsSystem.qtVersion }
    }

    // Copyright, license and where the code lives.
    Column {
        width: parent.width
        spacing: Theme.sp1

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Copyright © 2026 Adjamilton Junior and contributors.")
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textXs
        }
        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            textFormat: Text.StyledText
            linkColor: Theme.primary
            text: qsTr("Freesbee is free software under the <a href=\"%1\">BSD 2-Clause License</a>. Source code: <a href=\"%2\">%3</a>")
                  .arg(SettingsSystem.homepage + "/blob/main/LICENSE")
                  .arg(SettingsSystem.homepage)
                  .arg(SettingsSystem.homepage.replace(/^https?:\/\//, ""))
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textXs
            onLinkActivated: link => Qt.openUrlExternally(link)

            HoverHandler {
                cursorShape: parent.hoveredLink !== "" ? Qt.PointingHandCursor : Qt.ArrowCursor
            }
        }
        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: qsTr("Built with Qt (LGPL-3.0) and Mahina (MIT). Freesbee is an independent project, not an official project of the FreeBSD Project or the FreeBSD Foundation.")
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textXs
        }
    }

    RenameSheet { id: renameSheet }
    AuthSheet {}
}
