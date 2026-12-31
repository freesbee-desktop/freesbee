import QtQuick
import QtQuick.Effects
import QtQuick.Controls.Basic as QQC
import Freesbee.UI

// What a locked screen shows: the wallpaper, blurred and dimmed, the time and
// date, and the user with a password field. Every screen shows the same, so
// the field is wherever the keyboard goes.
//
// `auth` checks the password (Authenticator); with `sample` the clock is
// fixed, for the desktop preview and screenshots.
Item {
    id: root

    property var auth: null
    property bool sample: false

    // The user, from auth (or sample names).
    readonly property string fullName: auth ? auth.fullName : "Jamie Rivera"
    readonly property string initials: {
        const words = root.fullName.trim().split(/\s+/).filter(w => w.length > 0)
        if (words.length === 0)
            return "?"
        const first = words[0][0]
        return (words.length > 1 ? first + words[words.length - 1][0] : first).toUpperCase()
    }

    property date now: sample ? new Date(2026, 11, 6, 14, 32) : new Date()
    property string error: ""

    // The battery, for the corner; low as the shell's warning has it (10%,
    // on battery). The lock is always on navy, where Theme.warning is too
    // dark: this amber reads on it.
    PowerStatus { id: power; sample: root.sample }
    readonly property bool batteryLow: power.battery >= 0 && power.battery <= 10 && !power.onAC
    readonly property color lowColor: "#FFB070"

    Component.onCompleted: FreesbeeTheme.apply()

    function focusField() {
        field.forceActiveFocus()
    }

    Timer {
        running: !root.sample
        interval: 1000
        repeat: true
        triggeredOnStart: true
        onTriggered: root.now = new Date()
    }

    Connections {
        target: root.auth
        function onFailed(message) {
            root.error = message
            field.selectAll()
            shake.restart()
        }
    }

    // --------------------------------------------------------- Background
    // Opaque on its own: nothing of the desktop may show through.
    readonly property string backdropMode: root.sample ? "hive" : FreesbeeSettings.lockBackdrop
    readonly property bool useHive: backdropMode === "hive"
    readonly property bool useWallpaper: backdropMode === "wallpaper"

    Rectangle {
        anchors.fill: parent
        color: FreesbeeTheme.navy
    }
    HiveBackdrop {
        anchors.fill: parent
        visible: root.useHive
        dark: true
        animated: !root.sample && FreesbeeSettings.lockAnimate
        sample: root.sample
        // No lit cell behind the clock, the avatar or the password field.
        // Rounded up, so the clock's width changing by the minute does not
        // redraw the backdrop.
        clearWidth: Math.ceil(Math.max(clock.width, login.width) / 64) * 64 + 48
    }
    Wallpaper {
        id: wallpaper
        anchors.fill: parent
        source: root.useWallpaper ? FreesbeeSettings.wallpaperUrl : ""
        dark: true
        visible: false
    }
    // A blurred wallpaper when the user prefers their current wallpaper.
    MultiEffect {
        anchors.fill: parent
        visible: root.useWallpaper && !wallpaper.ownArt
        source: wallpaper
        blurEnabled: true
        blur: 1.0
        blurMax: 48
        autoPaddingEnabled: false
    }
    Rectangle {
        anchors.fill: parent
        visible: root.useWallpaper
        color: "#0E1A27"
        opacity: 0.55
    }

    // --------------------------------------------------------- Time, date
    Column {
        id: clock

        anchors { horizontalCenter: parent.horizontalCenter; top: parent.top; topMargin: parent.height * 0.12 }
        spacing: 4

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.now.toLocaleDateString(Qt.locale(), "dddd, MMMM d")
            color: "#FFFFFF"
            opacity: 0.9
            font.family: Theme.fontFamily
            font.pixelSize: 22
            font.weight: Font.Medium
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.now.toLocaleTimeString(Qt.locale(), Locale.ShortFormat).replace(/\s?(AM|PM)$/i, "")
            color: "#FFFFFF"
            font.family: Theme.fontFamily
            font.pixelSize: 96
            font.weight: Font.DemiBold
        }
    }

    // -------------------------------------------------------- Status corner
    // Where the top bar has it, so the eye finds it: the battery on a
    // laptop, nothing on a desktop. Quieter than the clock.
    Row {
        visible: power.battery >= 0
        anchors { top: parent.top; right: parent.right; topMargin: 18; rightMargin: 24 }
        spacing: 6

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: power.onAC ? Icons.batteryCharging
                : root.batteryLow ? Icons.batteryWarning
                : power.battery > 60 ? Icons.batteryHigh
                : power.battery > 25 ? Icons.batteryMedium
                : Icons.batteryLow
            color: root.batteryLow ? root.lowColor : "#FFFFFF"
            opacity: root.batteryLow ? 1 : 0.72
            font.family: "Phosphor"
            font.pixelSize: 20
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("%1%").arg(power.battery)
            color: root.batteryLow ? root.lowColor : "#FFFFFF"
            opacity: root.batteryLow ? 1 : 0.72
            font.family: Theme.fontFamily
            font.pixelSize: 13
            font.weight: Font.DemiBold
        }
    }

    // ------------------------------------------------------ User, password
    Column {
        id: login

        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: parent.height * 0.14 }
        spacing: 14

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 72
            height: 72
            radius: 36
            color: FreesbeeTheme.honey

            Text {
                anchors.centerIn: parent
                text: root.initials
                color: FreesbeeTheme.navy
                font.family: Theme.fontFamily
                font.pixelSize: 28
                font.weight: Font.DemiBold
            }
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.fullName
            color: "#FFFFFF"
            font.family: Theme.fontFamily
            font.pixelSize: 17
            font.weight: Font.DemiBold
        }

        Item {
            id: fieldBox

            anchors.horizontalCenter: parent.horizontalCenter
            width: 260
            height: 40

            QQC.TextField {
                id: field

                anchors.fill: parent
                focus: true
                enabled: !(root.auth && root.auth.busy)
                echoMode: TextInput.Password
                passwordCharacter: "•"
                placeholderText: qsTr("Enter Password")
                placeholderTextColor: Qt.rgba(1, 1, 1, 0.6)
                color: "#FFFFFF"
                selectionColor: Qt.rgba(1, 1, 1, 0.3)
                selectedTextColor: "#FFFFFF"
                font.family: Theme.fontFamily
                font.pixelSize: 15
                leftPadding: 16
                rightPadding: 44
                verticalAlignment: TextInput.AlignVCenter
                inputMethodHints: Qt.ImhSensitiveData | Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                Accessible.name: qsTr("Password")

                background: Rectangle {
                    radius: height / 2
                    color: Qt.rgba(1, 1, 1, field.activeFocus ? 0.22 : 0.16)
                    border.color: Qt.rgba(1, 1, 1, 0.35)
                    border.width: 1
                }

                onTextEdited: root.error = ""
                onAccepted: submit()
                Keys.onEscapePressed: { field.clear(); root.error = "" }

                function submit() {
                    if (field.text === "" || !root.auth)
                        return
                    root.auth.check(field.text)
                }
            }

            // Enter, as a button; a spinner while checking.
            Rectangle {
                id: go

                anchors { right: parent.right; rightMargin: 6; verticalCenter: parent.verticalCenter }
                width: 28
                height: 28
                radius: 14
                visible: field.text !== "" || (root.auth && root.auth.busy)
                color: goArea.containsMouse ? Qt.rgba(1, 1, 1, 0.35) : Qt.rgba(1, 1, 1, 0.22)

                Text {
                    anchors.centerIn: parent
                    visible: !(root.auth && root.auth.busy)
                    text: Icons.arrowRight
                    color: "#FFFFFF"
                    font.family: "Phosphor"
                    font.pixelSize: 15
                }
                Text {
                    anchors.centerIn: parent
                    visible: root.auth && root.auth.busy
                    text: Icons.circleNotch
                    color: "#FFFFFF"
                    font.family: "Phosphor"
                    font.pixelSize: 15
                    RotationAnimation on rotation {
                        running: root.auth && root.auth.busy
                        from: 0; to: 360; duration: 900; loops: Animation.Infinite
                    }
                }
                MouseArea {
                    id: goArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: field.submit()
                }
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Unlock")
            }

            SequentialAnimation {
                id: shake
                loops: 1
                NumberAnimation { target: fieldBox; property: "anchors.horizontalCenterOffset"; to: -10; duration: 50 }
                NumberAnimation { target: fieldBox; property: "anchors.horizontalCenterOffset"; to: 10; duration: 80 }
                NumberAnimation { target: fieldBox; property: "anchors.horizontalCenterOffset"; to: -6; duration: 70 }
                NumberAnimation { target: fieldBox; property: "anchors.horizontalCenterOffset"; to: 0; duration: 60 }
            }
        }

        // The last failure, or a hint.
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.error !== "" ? root.error : qsTr("Type your password to unlock")
            color: "#FFFFFF"
            opacity: root.error !== "" ? 1 : 0.7
            font.family: Theme.fontFamily
            font.pixelSize: 13
        }

        // A low battery is worth saying where the eye is: under the field.
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: root.batteryLow
            spacing: 6

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: Icons.batteryWarning
                color: root.lowColor
                font.family: "Phosphor"
                font.pixelSize: 16
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Battery low, %1%. Plug in the charger.").arg(power.battery)
                color: root.lowColor
                font.family: Theme.fontFamily
                font.pixelSize: 13
                font.weight: Font.Medium
            }
        }
    }
}
