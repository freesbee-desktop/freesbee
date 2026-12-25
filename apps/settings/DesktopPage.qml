import QtQuick
import Freesbee.UI
import Freesbee.Settings

// Desktop: what it shows besides the desktop folder's contents.
SettingsPage {
    title: qsTr("Desktop")

    SettingsGroup {
        heading: qsTr("Show on the desktop")
        note: qsTr("You can also hide them from their menu on the desktop.")

        SettingToggle {
            label: qsTr("Home")
            checked: FreesbeeSettings.showHomeOnDesktop
            onToggled: checked => FreesbeeSettings.showHomeOnDesktop = checked
        }
        SettingToggle {
            label: qsTr("Trash")
            checked: FreesbeeSettings.showTrashOnDesktop
            onToggled: checked => FreesbeeSettings.showTrashOnDesktop = checked
        }
    }

    SettingsGroup {
        note: qsTr("Files, folders and shortcuts on the desktop live in this folder. Add an app from the app grid with \"Add to Desktop\".")

        SettingRow {
            label: qsTr("Desktop folder")
            description: SettingsSystem.displayPath(SettingsSystem.desktopFolder)

            Button {
                text: qsTr("Open")
                variant: Button.Variant.Outlined
                size: Button.Size.Sm
                onClicked: SettingsSystem.open(SettingsSystem.desktopFolder)
            }
        }
    }
}
