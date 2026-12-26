import QtQuick
import Freesbee.UI
import Freesbee.Settings

// Language: the session's language, saved as session/language (a locale
// name such as "pt_BR"; unset follows the login). freesbee-session sets LANG
// from it, so it applies from the next login, to Freesbee and to other apps.
SettingsPage {
    id: page

    title: qsTr("Language")

    readonly property string key: "session/language"
    readonly property string chosen: FreesbeeSettings.revision >= 0 ? FreesbeeSettings.value(key, "") : ""

    SettingsGroup {
        note: qsTr("Freesbee and its apps use this language from the next time you log in. Other apps follow it too when they are translated.")

        ChoiceRow {
            label: qsTr("Language")
            dropdownWidth: 240
            current: page.chosen
            choices: [{ value: "", label: qsTr("Same as the login (%1)").arg(SettingsSystem.loginLanguage) }]
                     .concat(SettingsSystem.languages)
            onChosen: value => FreesbeeSettings.setValue(page.key, value, "")
        }
    }

    SettingsGroup {
        visible: page.chosen !== SettingsSystem.sessionLanguage

        SettingRow {
            label: qsTr("Log out to use the new language")
            description: qsTr("Save your work first: open apps close.")

            Button {
                text: qsTr("Log Out")
                variant: Button.Variant.Outlined
                size: Button.Size.Sm
                onClicked: SettingsSystem.logOut()
            }
        }
    }
}
