import QtQuick
import QtQuick.Layouts
import Freesbee.UI

// Quick settings: opens under the status icons of the top bar.
// The owner sets the values and acts on the signals; in freesbee-shell they
// come from FreeBSD (System). A slider at -1 and a tile whose show* is false
// are hidden, so nothing here pretends to work.
// Wi-Fi switches through freesbee-helperd; its chevron opens the networks in
// Settings; Do Not Disturb holds back notification banners. TODO: Bluetooth.
Rectangle {
    id: root

    property bool wifi: true
    property string wifiNetwork: ""
    property bool bluetooth: false
    property bool doNotDisturb: false
    property real brightness: 70      // percent; -1 hides the slider
    property real volume: 45          // percent; -1 hides the slider
    property bool muted: false        // the speaker by the slider mutes
    property bool showBluetooth: true
    property bool showDoNotDisturb: true
    property bool showSession: true   // Settings, Lock and Power off
    property bool wifiToggleable: true
    property bool showWifi: true
    property int battery: -1          // percent; -1 hides the battery row
    property bool charging: false
    property int updates: 0           // pending updates; 0 hides the card
    property string userName: ""
    // What is playing (in freesbee-shell, MediaPlayers): hidden with no player.
    property bool mediaShown: false
    property string mediaPlayer: ""    // the player's name
    property string mediaTitle: ""
    property string mediaArtist: ""
    property url mediaArt: ""          // cover art, a local file; "" shows a note
    property bool mediaPlaying: false
    property bool mediaCanPlayPause: true
    property bool mediaCanNext: true
    property bool mediaCanPrevious: true
    property int mediaPlayers: 0       // more than one: a button steps through them

    signal brightnessMoved(real value)
    signal volumeMoved(real value)
    signal mutedToggled(bool muted)
    signal openSettings()
    signal wifiToggled(bool on)
    signal doNotDisturbToggled(bool on)
    signal openWifiSettings()
    signal openUpdates()
    signal lock()
    signal powerOff()
    signal mediaPlayPause()
    signal mediaNext()
    signal mediaPrevious()
    signal mediaRaise()            // the art: bring the player forward
    signal mediaSwitch()

    width: 340

    // The speaker: crossed out when muted, then no, one or two waves.
    function speakerIcon(volume, muted) {
        return muted ? Icons.speakerSlash
             : volume <= 0 ? Icons.speakerNone
             : volume < 50 ? Icons.speakerLow
             : Icons.speakerHigh
    }
    implicitHeight: layout.implicitHeight + 32
    radius: 14
    color: FreesbeeTheme.raised
    border.color: FreesbeeTheme.edge
    border.width: 1

    ElevationShadow {
        level: 2
        radius: root.radius
    }

    LitEdge {
        cornerRadius: root.radius
    }

    Accessible.role: Accessible.Dialog
    Accessible.name: qsTr("Quick settings")

    ColumnLayout {
        id: layout

        anchors.fill: parent
        anchors.margins: 16
        spacing: 14

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            rowSpacing: 10
            columnSpacing: 10

            QuickToggle {
                id: wifiTile
                visible: root.showWifi
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                icon: root.wifi ? Icons.wifiHigh : Icons.wifiSlash
                name: qsTr("Wi-Fi")
                onText: root.wifiNetwork !== "" ? root.wifiNetwork : qsTr("Not connected")
                offText: qsTr("Off")
                interactive: root.wifiToggleable
                hasDetail: true
                detailName: qsTr("Wi-Fi Settings")
                checked: root.wifi
                onToggled: {
                    root.wifiToggled(checked)
                    // The owner sets root.wifi; keep following it.
                    checked = Qt.binding(() => root.wifi)
                }
                onDetailRequested: root.openWifiSettings()
            }

            QuickToggle {
                visible: root.showBluetooth
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                icon: Icons.bluetooth
                name: qsTr("Bluetooth")
                checked: root.bluetooth
                onToggled: root.bluetooth = checked
            }

            QuickToggle {
                visible: root.showDoNotDisturb
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                icon: Icons.bellSlash
                name: qsTr("Do Not Disturb")
                checked: root.doNotDisturb
                onToggled: {
                    root.doNotDisturbToggled(checked)
                    checked = Qt.binding(() => root.doNotDisturb)
                }
            }

            QuickToggle {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                icon: Icons.moon
                name: qsTr("Dark Mode")
                checked: Theme.dark
                onToggled: FreesbeeTheme.setDark(checked)
            }
        }

        Text {
            visible: root.brightness >= 0
            text: qsTr("Brightness")
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
            font.weight: Theme.weightMedium
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: -Theme.sp2
            visible: root.brightness >= 0
            spacing: Theme.sp2

            // The same width as the speaker button below, so the bars line up.
            Item {
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                Layout.leftMargin: -6

                Icon {
                    anchors.centerIn: parent
                    name: Icons.sun
                    size: FreesbeeTheme.iconMd
                    color: Theme.textSecondary
                }
            }

            Slider {
                Layout.fillWidth: true
                from: 0
                to: 100
                value: Math.max(0, root.brightness)
                onMoved: root.brightnessMoved(value)
            }
        }

        Text {
            visible: root.volume >= 0
            text: root.muted ? qsTr("Volume · muted") : qsTr("Volume")
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
            font.weight: Theme.weightMedium
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: -Theme.sp2
            visible: root.volume >= 0
            spacing: Theme.sp2

            // Mutes and unmutes, keeping the level.
            Rectangle {
                id: speaker

                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                Layout.leftMargin: -6
                radius: Theme.radiusMd
                color: speakerArea.pressed ? Theme.borderStrong
                     : speakerArea.containsMouse ? Theme.hover
                     : "transparent"
                activeFocusOnTab: true
                Accessible.role: Accessible.Button
                Accessible.name: root.muted ? qsTr("Unmute") : qsTr("Mute")
                Keys.onSpacePressed: root.mutedToggled(!root.muted)

                Icon {
                    anchors.centerIn: parent
                    name: root.speakerIcon(root.volume, root.muted)
                    size: FreesbeeTheme.iconMd
                    color: root.muted ? Theme.textSecondary : Theme.textPrimary
                }

                MouseArea {
                    id: speakerArea

                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.mutedToggled(!root.muted)
                }
            }

            Slider {
                Layout.fillWidth: true
                from: 0
                to: 100
                value: Math.max(0, root.volume)
                onMoved: root.volumeMoved(value)
            }
        }

        // Now playing: the current player, its art and its controls.
        Rectangle {
            Layout.fillWidth: true
            visible: root.mediaShown
            implicitHeight: mediaRow.implicitHeight + 20
            radius: 12
            color: Theme.surfaceVariant

            Accessible.role: Accessible.Grouping
            Accessible.name: qsTr("Now playing")

            RowLayout {
                id: mediaRow

                anchors.fill: parent
                anchors.margins: 10
                spacing: 12

                // The art, or a note on Freesbee's navy; a click shows the player.
                Rectangle {
                    implicitWidth: 44
                    implicitHeight: 44
                    radius: 8
                    color: FreesbeeTheme.plate
                    clip: true

                    Accessible.role: Accessible.Button
                    Accessible.name: qsTr("Show %1").arg(root.mediaPlayer)

                    Icon {
                        visible: art.status !== Image.Ready
                        anchors.centerIn: parent
                        name: Icons.musicNotes
                        size: FreesbeeTheme.iconLg
                        color: "#FFFFFF"
                    }
                    Image {
                        id: art
                        anchors.fill: parent
                        source: root.mediaArt
                        sourceSize: Qt.size(88, 88)
                        fillMode: Image.PreserveAspectCrop
                        asynchronous: true
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.mediaRaise()
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Text {
                        Layout.fillWidth: true
                        text: root.mediaTitle !== "" ? root.mediaTitle : root.mediaPlayer
                        elide: Text.ElideRight
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                        font.weight: Font.DemiBold
                        color: Theme.textPrimary
                    }
                    Text {
                        Layout.fillWidth: true
                        text: root.mediaTitle !== "" && root.mediaArtist !== ""
                              ? qsTr("%1 · %2").arg(root.mediaArtist).arg(root.mediaPlayer)
                              : root.mediaTitle !== "" ? root.mediaPlayer
                              : root.mediaPlaying ? qsTr("Playing") : qsTr("Not playing")
                        elide: Text.ElideRight
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textXs
                        color: Theme.textSecondary
                    }
                }

                Row {
                    spacing: 0

                    Button {
                        visible: root.mediaPlayers > 1
                        iconName: Icons.arrowsLeftRight
                        iconOnly: true
                        size: Button.Size.Sm
                        variant: Button.Variant.Ghost
                        Accessible.name: qsTr("Other player")
                        onClicked: root.mediaSwitch()
                    }
                    Button {
                        iconName: Icons.skipBack
                        iconOnly: true
                        size: Button.Size.Sm
                        variant: Button.Variant.Ghost
                        enabled: root.mediaCanPrevious
                        Accessible.name: qsTr("Previous")
                        onClicked: root.mediaPrevious()
                    }
                    Button {
                        iconName: root.mediaPlaying ? Icons.pause : Icons.play
                        iconOnly: true
                        size: Button.Size.Sm
                        variant: Button.Variant.Ghost
                        enabled: root.mediaCanPlayPause
                        Accessible.name: root.mediaPlaying ? qsTr("Pause") : qsTr("Play")
                        onClicked: root.mediaPlayPause()
                    }
                    Button {
                        iconName: Icons.skipForward
                        iconOnly: true
                        size: Button.Size.Sm
                        variant: Button.Variant.Ghost
                        enabled: root.mediaCanNext
                        Accessible.name: qsTr("Next")
                        onClicked: root.mediaNext()
                    }
                }
            }
        }

        ProgressBar {
            Layout.fillWidth: true
            visible: root.battery >= 0
            label: root.charging ? qsTr("Battery · charging") : qsTr("Battery")
            showValue: true
            value: root.battery / 100
            colorScheme: root.battery <= 15 ? ProgressBar.Color.Error : ProgressBar.Color.Success
        }

        // Pending updates
        Rectangle {
            Layout.fillWidth: true
            visible: root.updates > 0
            implicitHeight: updatesRow.implicitHeight + 24
            radius: 12
            color: Theme.surfaceVariant

            RowLayout {
                id: updatesRow

                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 10
                spacing: 12

                Rectangle {
                    implicitWidth: 34
                    implicitHeight: 34
                    radius: 9
                    color: "#B86E08"

                    Icon {
                        anchors.centerIn: parent
                        name: Icons.downloadSimple
                        size: FreesbeeTheme.iconMd
                        color: "#FFFFFF"
                    }
                }

                Text {
                    Layout.fillWidth: true
                    // Plain English plurals until the English .ts file exists (qsTr's %n
                    // only picks a plural form from a loaded translation).
                    text: root.updates === 1 ? qsTr("1 update available")
                                             : qsTr("%1 updates available").arg(root.updates)
                    elide: Text.ElideRight
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }

                Button {
                    text: qsTr("Open")
                    size: Button.Size.Sm
                    variant: Button.Variant.Tonal
                    onClicked: root.openUpdates()
                }
            }
        }

        // User and session
        Divider { Layout.fillWidth: true; visible: root.showSession }

        RowLayout {
            Layout.fillWidth: true
            visible: root.showSession
            spacing: 8

            Avatar {
                name: root.userName
                size: Avatar.Size.Sm
            }

            Text {
                Layout.fillWidth: true
                text: root.userName
                elide: Text.ElideRight
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }

            Button {
                iconName: Icons.gear
                iconOnly: true
                variant: Button.Variant.Neutral
                radius: Theme.radiusMd
                Accessible.name: qsTr("Settings")
                onClicked: root.openSettings()
            }

            Button {
                iconName: Icons.lock
                iconOnly: true
                variant: Button.Variant.Neutral
                radius: Theme.radiusMd
                Accessible.name: qsTr("Lock")
                onClicked: root.lock()
            }

            Button {
                iconName: Icons.power
                iconOnly: true
                variant: Button.Variant.Neutral
                radius: Theme.radiusMd
                Accessible.name: qsTr("Power off")
                onClicked: root.powerOff()
            }
        }
    }
}
