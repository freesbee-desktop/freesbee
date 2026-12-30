pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Dialogs
import Freesbee.UI
import Freesbee.Settings

// Wallpaper: freesbee's own (the tagline, which follows light and dark
// mode), a picture shipped with freesbee, or any picture.
SettingsPage {
    id: page

    title: qsTr("Wallpaper")

    readonly property string current: FreesbeeSettings.wallpaper
    readonly property bool missing: current !== "" && !SettingsSystem.exists(current)

    // The choices: freesbee's own, the shipped pictures, and the current
    // picture when it is none of those.
    readonly property var choices: {
        const list = [""].concat(SettingsSystem.wallpapers)
        if (current !== "" && list.indexOf(current) < 0)
            list.push(current)
        return list
    }

    function fileName(path) {
        return path === "" ? qsTr("Freesbee") : path.slice(path.lastIndexOf("/") + 1)
    }

    // The preview: the desktop as it looks now.
    Rectangle {
        width: Math.min(parent.width, 420)
        height: Math.round(width * 10 / 16)
        anchors.horizontalCenter: parent.horizontalCenter
        radius: Theme.radiusMd
        color: Theme.border
        clip: true

        WallpaperView {
            anchors { fill: parent; margins: 1 }
            source: FreesbeeSettings.wallpaperUrl
        }
    }

    SettingsGroup {
        heading: qsTr("Pictures")
        note: page.missing ? qsTr("%1 is missing; the desktop shows Freesbee's wallpaper until you choose another.")
                                 .arg(SettingsSystem.displayPath(page.current))
                           : ""

        Item {
            width: parent.width
            height: grid.implicitHeight + Theme.sp4 * 2

            Flow {
                id: grid
                anchors { left: parent.left; right: parent.right; top: parent.top; margins: Theme.sp4 }
                spacing: Theme.sp3

                Repeater {
                    model: page.choices
                    delegate: Column {
                        id: choice

                        required property string modelData
                        readonly property bool selected: page.current === modelData

                        spacing: Theme.sp1

                        Rectangle {
                            width: 128
                            height: 80
                            radius: Theme.radiusSm
                            color: choice.selected ? Theme.primary : Theme.border
                            clip: true

                            Accessible.role: Accessible.RadioButton
                            Accessible.name: page.fileName(choice.modelData)
                            Accessible.checked: choice.selected

                            WallpaperView {
                                anchors { fill: parent; margins: choice.selected ? 3 : 1 }
                                source: choice.modelData === "" ? "" : "file://" + choice.modelData
                            }

                            Icon {
                                visible: choice.modelData !== "" && !SettingsSystem.exists(choice.modelData)
                                anchors.centerIn: parent
                                name: Icons.warning
                                size: FreesbeeTheme.iconLg
                                color: Theme.warning
                            }

                            HoverHandler { cursorShape: Qt.PointingHandCursor }
                            TapHandler { onTapped: FreesbeeSettings.wallpaper = choice.modelData }
                        }

                        Text {
                            width: 128
                            horizontalAlignment: Text.AlignHCenter
                            text: page.fileName(choice.modelData)
                            elide: Text.ElideMiddle
                            color: Theme.textSecondary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textXs
                        }
                    }
                }

                // Choose any picture.
                Column {
                    spacing: Theme.sp1

                    Rectangle {
                        width: 128
                        height: 80
                        radius: Theme.radiusSm
                        color: addHover.hovered ? Theme.hover : Theme.surfaceVariant
                        border.color: Theme.border

                        Accessible.role: Accessible.Button
                        Accessible.name: qsTr("Choose a Picture…")

                        Icon {
                            anchors.centerIn: parent
                            name: Icons.plus
                            size: FreesbeeTheme.iconLg
                            color: Theme.textSecondary
                        }

                        HoverHandler { id: addHover; cursorShape: Qt.PointingHandCursor }
                        TapHandler { onTapped: dialog.open() }
                    }

                    Text {
                        width: 128
                        horizontalAlignment: Text.AlignHCenter
                        text: qsTr("Choose…")
                        color: Theme.textSecondary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textXs
                    }
                }
            }
        }
    }

    SettingsGroup {
        heading: qsTr("Lock & Login Screen")

        ChoiceRow {
            label: qsTr("Background")
            description: qsTr("What appears behind the clock and password prompt.")
            current: FreesbeeSettings.lockBackdrop
            choices: [
                { value: "hive",      label: qsTr("Hive") },
                { value: "wallpaper", label: qsTr("Current Wallpaper") },
                { value: "solid",     label: qsTr("Solid Color") }
            ]
            onChosen: value => FreesbeeSettings.lockBackdrop = value
        }

        SettingToggle {
            visible: FreesbeeSettings.lockBackdrop === "hive"
            label: qsTr("Animate honeycomb")
            description: qsTr("Gently light up individual cells at random.")
            checked: FreesbeeSettings.lockAnimate
            onToggled: checked => FreesbeeSettings.lockAnimate = checked
        }
    }

    FileDialog {
        id: dialog
        title: qsTr("Choose a Picture")
        currentFolder: "file://" + SettingsSystem.picturesFolder
        nameFilters: [qsTr("Pictures (*.jpg *.jpeg *.png *.webp)")]
        onAccepted: FreesbeeSettings.wallpaper = SettingsSystem.localPath(selectedFile)
    }
}
