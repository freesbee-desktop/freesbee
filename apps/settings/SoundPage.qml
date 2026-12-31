pragma ComponentBehavior: Bound
import QtQuick
import Freesbee.UI
import Freesbee.Settings

// Sound: the main volume and mute (the same as quick settings), and the
// sound effects: on or off, their own volume, and the drop when the volume
// changes. Saved in settings.ini's [sound] (keys and defaults in
// common/sound); the shell follows at once.
SettingsPage {
    id: page

    title: qsTr("Sound")

    // Reading revision makes a binding that calls this follow the file.
    function setting(key, fallback) {
        return FreesbeeSettings.revision >= 0 ? FreesbeeSettings.value(key, fallback) : fallback
    }

    readonly property bool hasOutput: Sound.volume >= 0
    readonly property bool effectsOn: setting("sound/effects", Sound.effects)

    // The volume, once it stops moving: the drop, as the shell plays it.
    Timer {
        id: volumeHeard
        interval: 300
        onTriggered: {
            if (page.effectsOn && page.setting("sound/volumeFeedback", Sound.volumeFeedback))
                Sound.preview("audio-volume-change", page.setting("sound/effectsVolume", Sound.effectsVolume))
        }
    }

    // The effects volume, once it stops moving: a notification at that level.
    Timer {
        id: effectsHeard
        interval: 300
        onTriggered: Sound.preview("message-new-instant", Math.round(effectsVolume.value))
    }

    SettingsGroup {
        heading: qsTr("Output")
        note: page.hasOutput ? "" : qsTr("No sound device was found.")

        SettingRow {
            label: qsTr("Volume")
            description: page.hasOutput ? Sound.output : qsTr("Not available")

            Row {
                visible: page.hasOutput
                anchors.verticalCenter: parent.verticalCenter
                spacing: Theme.sp2

                Icon {
                    anchors.verticalCenter: parent.verticalCenter
                    name: Sound.muted || Sound.volume === 0 ? Icons.speakerSlash : Icons.speakerLow
                    size: FreesbeeTheme.iconSm
                    color: Theme.textSecondary
                }
                Slider {
                    width: 220
                    anchors.verticalCenter: parent.verticalCenter
                    from: 0
                    to: 100
                    stepSize: 1
                    value: Math.max(0, Sound.volume)
                    onMoved: {
                        Sound.setVolume(Math.round(value))
                        volumeHeard.restart()
                    }
                    Accessible.name: qsTr("Volume")
                }
                Icon {
                    anchors.verticalCenter: parent.verticalCenter
                    name: Icons.speakerHigh
                    size: FreesbeeTheme.iconSm
                    color: Theme.textSecondary
                }
            }
        }
        SettingRow {
            visible: page.hasOutput
            label: qsTr("Test")
            description: qsTr("A sound at the main volume")

            Button {
                objectName: "soundTest"
                text: qsTr("Play")
                variant: Button.Variant.Outlined
                size: Button.Size.Sm
                anchors.verticalCenter: parent.verticalCenter
                // Settings plays it itself, on the device the shell uses:
                // what you hear is the output, not the shell.
                onClicked: Sound.preview("desktop-login", 100)
                Accessible.name: qsTr("Play a test sound")
            }
        }
        SettingToggle {
            visible: page.hasOutput && Sound.canMute
            label: qsTr("Mute")
            checked: Sound.muted
            onToggled: checked => Sound.setMuted(checked)
        }
    }

    SettingsGroup {
        heading: qsTr("Sound Effects")
        note: qsTr("Do Not Disturb silences sound effects, except the low battery warning.")

        SettingToggle {
            label: qsTr("Play sound effects")
            description: qsTr("Notifications, the volume, the charger, USB devices and the low battery")
            checked: page.effectsOn
            onToggled: checked => FreesbeeSettings.setValue("sound/effects", checked, Sound.effects)
        }
        SettingRow {
            enabled: page.effectsOn
            opacity: enabled ? 1 : 0.5
            label: qsTr("Effects volume")
            description: qsTr("A share of the main volume")

            Row {
                anchors.verticalCenter: parent.verticalCenter
                spacing: Theme.sp2

                Icon {
                    anchors.verticalCenter: parent.verticalCenter
                    name: Icons.speakerLow
                    size: FreesbeeTheme.iconSm
                    color: Theme.textSecondary
                }
                Slider {
                    id: effectsVolume
                    width: 220
                    anchors.verticalCenter: parent.verticalCenter
                    from: 5
                    to: 100
                    stepSize: 1
                    value: page.setting("sound/effectsVolume", Sound.effectsVolume)
                    onMoved: {
                        FreesbeeSettings.setValue("sound/effectsVolume", Math.round(value), Sound.effectsVolume)
                        effectsHeard.restart()
                    }
                    Accessible.name: qsTr("Effects volume")
                }
                Icon {
                    anchors.verticalCenter: parent.verticalCenter
                    name: Icons.speakerHigh
                    size: FreesbeeTheme.iconSm
                    color: Theme.textSecondary
                }
            }
        }
        SettingToggle {
            enabled: page.effectsOn
            opacity: enabled ? 1 : 0.5
            label: qsTr("Play sound when the volume changes")
            checked: page.setting("sound/volumeFeedback", Sound.volumeFeedback)
            onToggled: checked => FreesbeeSettings.setValue("sound/volumeFeedback", checked, Sound.volumeFeedback)
        }
    }
}
