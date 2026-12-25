import QtQuick
import QtQuick.Window
import Freesbee.UI

// Warns while the laptop runs on battery: once at 10% (low) and once at 5%
// (critical), in the top right corner under the top bar, over every window.
// It stays until dismissed or the charger is plugged in; plugging in also
// resets it, so the next discharge warns again.
//
// main.cpp puts it on the overlay layer, without the keyboard.
Window {
    id: win

    // "", "low" or "critical".
    property string level: ""
    // The lowest threshold already warned about in this discharge.
    property int warned: 101

    function check() {
        const battery = System.battery
        if (battery < 0 || System.onAC) {
            win.level = ""
            win.warned = 101
            return
        }
        if (battery <= 5 && win.warned > 5) {
            win.warned = 5
            win.level = "critical"
        } else if (battery <= 10 && win.warned > 10) {
            win.warned = 10
            win.level = "low"
        }
    }

    width: card.width
    height: card.height
    visible: level !== ""
    color: "transparent"
    title: qsTr("Freesbee battery warning")
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.WindowDoesNotAcceptFocus

    Connections {
        target: System
        function onChanged() { win.check() }
    }
    // Not at once: main.cpp sets up the layer surface first, and a window
    // must not be shown before that.
    Component.onCompleted: {
        FreesbeeTheme.apply()
        Qt.callLater(win.check)
    }

    BatteryWarningCard {
        id: card
        level: win.level !== "" ? win.level : "low"
        percent: Math.max(0, System.battery)
        canSuspend: System.canSuspend
        onDismissed: win.level = ""
        onSleepRequested: {
            win.level = ""
            System.suspend()
        }
    }
}
