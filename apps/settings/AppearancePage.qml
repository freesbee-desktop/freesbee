pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Dialogs
import Freesbee.UI
import Freesbee.Settings

// Appearance: light or dark mode, the wallpaper, and the lock screen's
// background, for the shell and every Freesbee app. The mode is chosen on a
// picture of the desktop in that mode, with its wallpaper; the accent comes
// with the mode (navy in light, honey in dark), so the cards say it.
SettingsPage {
    id: page

    title: qsTr("Appearance")

    // "wallpaper": scrolled to the wallpaper (freesbee-settings wallpaper,
    // the desktop's Change Wallpaper…). Set by SettingsView.
    property string anchor: ""

    readonly property string current: FreesbeeSettings.wallpaper
    readonly property bool missing: current !== "" && !SettingsSystem.exists(current)

    // The choices: Freesbee's own, the shipped pictures, and the current
    // picture when it is none of those.
    readonly property var choices: {
        const list = [""].concat(SettingsSystem.wallpapers)
        if (current !== "" && list.indexOf(current) < 0)
            list.push(current)
        return list
    }

    function fileName(path) {
        return path === "" ? qsTr("Signature") : path.slice(path.lastIndexOf("/") + 1)
    }

    function scrollToAnchor() {
        // A ScrollView's content item is its Flickable.
        const flickable = page.contentItem as Flickable
        if (page.anchor === "wallpaper" && flickable)
            flickable.contentY = Math.max(0, wallpaperGroup.y - Theme.sp5)
    }
    onAnchorChanged: Qt.callLater(scrollToAnchor)
    Component.onCompleted: Qt.callLater(scrollToAnchor)

    // The desktop in one mode, as it will look: its wallpaper, both bars, a
    // window with the accent on its button, the dock's plates.
    component ModeCard: Column {
        id: card

        property bool dark: false
        property string label: ""
        property string accent: ""
        readonly property bool selected: FreesbeeSettings.darkMode === dark
        // The mode's own colours, whatever mode Settings is in.
        readonly property color barColor: dark ? "#141A22" : "#F4F5F7"
        readonly property color lineColor: dark ? "#3E4A5A" : "#C9CED6"
        readonly property color softLineColor: dark ? "#2A3A50" : "#E8EAEE"
        readonly property color accentColor: dark ? FreesbeeTheme.honey : FreesbeeTheme.navy

        width: (page.availableWidth - Theme.sp6 * 2 - Theme.sp4) / 2
        spacing: Theme.sp2

        Rectangle {
            width: parent.width
            height: Math.round(width * 10 / 16)
            radius: Theme.radiusLg + 3
            color: "transparent"
            border.width: card.selected ? 3 : 1
            border.color: card.selected ? Theme.primary : Theme.border

            Accessible.role: Accessible.RadioButton
            Accessible.name: card.label
            Accessible.description: card.accent
            Accessible.checked: card.selected

            Rectangle {
                id: screen
                anchors { fill: parent; margins: 5 }
                radius: Theme.radiusLg - 2
                clip: true
                color: card.dark ? FreesbeeTheme.navy : FreesbeeTheme.offWhite

                // Drawn at a screen's size and scaled down, as WallpaperView.
                Wallpaper {
                    width: 1440
                    height: 900
                    dark: card.dark
                    source: page.current === "" || page.missing ? "" : "file://" + page.current
                    transformOrigin: Item.TopLeft
                    scale: Math.max(screen.width / width, screen.height / height)
                }

                // The top bar, with the mark.
                Rectangle {
                    width: parent.width
                    height: 12
                    color: card.barColor

                    HiveMark {
                        x: 6
                        anchors.verticalCenter: parent.verticalCenter
                        size: 7
                        color: card.accentColor
                    }
                    Rectangle { x: 17; y: 5; width: 22; height: 3; radius: 1.5; color: card.lineColor }
                    Rectangle {
                        anchors { right: parent.right; rightMargin: 6 }
                        y: 5; width: 26; height: 3; radius: 1.5
                        color: card.lineColor
                    }
                }

                // A window.
                Rectangle {
                    x: Math.round(parent.width * 0.40)
                    y: Math.round(parent.height * 0.20)
                    width: Math.round(parent.width * 0.46)
                    height: Math.round(parent.height * 0.56)
                    radius: 5
                    color: card.dark ? "#1D2838" : "#FFFFFF"
                    border.color: card.dark ? "#2A323D" : "#E4E6EA"

                    Rectangle { x: 8; y: 8; width: parent.width * 0.4; height: 4; radius: 2; color: card.lineColor }
                    Rectangle { x: 8; y: 20; width: parent.width * 0.7; height: 4; radius: 2; color: card.softLineColor }
                    Rectangle { x: 8; y: 30; width: parent.width * 0.55; height: 4; radius: 2; color: card.softLineColor }
                    Rectangle {
                        anchors { right: parent.right; bottom: parent.bottom; margins: 8 }
                        width: 30; height: 11; radius: 3
                        color: card.accentColor
                    }
                }

                // The bottom bar, with three apps on their plates
                // (FreesbeeTheme.plate's two colours).
                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: 15
                    color: card.barColor

                    Row {
                        anchors.centerIn: parent
                        spacing: 3

                        Repeater {
                            model: 3
                            Rectangle {
                                width: 9; height: 9; radius: 2.5
                                color: card.dark ? "#24456B" : "#1B3552"
                            }
                        }
                    }
                }
            }

            // The chosen mode's check.
            Rectangle {
                visible: card.selected
                anchors { right: parent.right; top: parent.top; margins: 12 }
                width: 22; height: 22; radius: 11
                color: Theme.primary

                Icon {
                    anchors.centerIn: parent
                    name: Icons.check
                    size: FreesbeeTheme.iconSm
                    color: Theme.textOnPrimary
                }
            }

            HoverHandler { cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: FreesbeeSettings.darkMode = card.dark }
        }

        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 2

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: card.label
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textBase
                font.weight: card.selected ? Font.DemiBold : Font.Medium
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: card.accent
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textXs
            }
        }
    }

    // ------------------------------------------------------------- The mode
    Column {
        width: parent.width
        spacing: Theme.sp3

        Row {
            spacing: Theme.sp4
            ModeCard { label: qsTr("Light"); accent: qsTr("Off-white, with navy"); dark: false }
            ModeCard { label: qsTr("Dark"); accent: qsTr("Navy, with honey"); dark: true }
        }

        Text {
            width: parent.width
            text: qsTr("Freesbee's own apps and the desktop change at once. Other apps follow once they support it.")
            wrapMode: Text.Wrap
            leftPadding: Theme.sp1
            rightPadding: Theme.sp1
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textXs
        }
    }

    // -------------------------------------------------------- The wallpaper
    SettingsGroup {
        id: wallpaperGroup

        heading: qsTr("Wallpaper")
        note: page.missing ? qsTr("%1 is missing; the desktop shows Freesbee's wallpaper until you choose another.")
                                 .arg(SettingsSystem.displayPath(page.current))
                           : qsTr("Signature follows light and dark mode.")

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
                            width: 156
                            height: 98
                            radius: Theme.radiusMd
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
                            width: 156
                            horizontalAlignment: Text.AlignHCenter
                            text: page.fileName(choice.modelData)
                            elide: Text.ElideMiddle
                            color: choice.selected ? Theme.textPrimary : Theme.textSecondary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textXs
                            font.weight: choice.selected ? Font.DemiBold : Font.Normal
                        }
                    }
                }

                // Choose any picture.
                Column {
                    spacing: Theme.sp1

                    Rectangle {
                        width: 156
                        height: 98
                        radius: Theme.radiusMd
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
                        width: 156
                        horizontalAlignment: Text.AlignHCenter
                        text: qsTr("Choose a Picture…")
                        color: Theme.textSecondary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textXs
                    }
                }
            }
        }
    }

    // ------------------------------------------------------ The lock screen
    SettingsGroup {
        heading: qsTr("Lock Screen")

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

    // ------------------------------------------------------------- Motion
    SettingsGroup {
        heading: qsTr("Motion")

        SettingToggle {
            label: qsTr("Reduce motion")
            description: qsTr("Menus, panels and the app grid appear at once, without fading.")
            checked: FreesbeeSettings.revision >= 0 && FreesbeeSettings.value("appearance/reduceMotion", false)
            onToggled: checked => FreesbeeSettings.setValue("appearance/reduceMotion", checked, false)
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
