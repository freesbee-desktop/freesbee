import QtQuick
import Freesbee.UI
import Freesbee.Settings

// About: this computer and the software on it. Read-only for now; renaming
// the computer needs the privileged helper (notes: settings).
SettingsPage {
    title: qsTr("About")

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

        SettingRow { label: qsTr("Computer name"); value: SettingsSystem.hostName }
        SettingRow { label: qsTr("System"); value: SettingsSystem.osName }
        SettingRow { label: qsTr("Kernel"); value: SettingsSystem.kernel }
        SettingRow { label: qsTr("Freesbee"); value: SettingsSystem.freesbeeVersion }
        SettingRow { label: qsTr("Qt"); value: SettingsSystem.qtVersion }
    }
}
