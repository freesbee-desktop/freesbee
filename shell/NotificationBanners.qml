import QtQuick
import QtQuick.Window
import Freesbee.UI

// The top right corner under the top bar, over every window: the low battery
// warning first, then notification banners (newest on top). The window is as
// tall as what it shows and hides when there is nothing.
//
// The battery warning comes once at 10% (low) and once at 5% (critical)
// while on battery, with the low battery sound (even in Do Not Disturb). It stays until dismissed or the charger is plugged in;
// plugging in also resets it, so the next discharge warns again.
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
            Sounds.play("battery-low")
        } else if (battery <= 10 && win.warned > 10) {
            win.warned = 10
            win.level = "low"
            Sounds.play("battery-low")
        }
    }

    readonly property int shadowSpace: 22

    width: 360 + shadowSpace * 2
    height: Math.max(1, stack.implicitHeight + shadowSpace * 2)
    // Hidden while a top bar panel is open (the calendar with the notification
    // center, quick settings): it sits in the same corner and would
    // peek out from under the panel. The warning and the banners come back
    // when the panel closes.
    visible: (level !== "" || Notifications.banners.count > 0) && ShellState.topPanel === ""
    color: "transparent"
    title: qsTr("Freesbee notifications")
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

    Column {
        id: stack
        x: win.shadowSpace
        y: win.shadowSpace
        width: 360
        spacing: Theme.sp2

        BatteryWarningCard {
            visible: win.level !== ""
            level: win.level !== "" ? win.level : "low"
            percent: Math.max(0, System.battery)
            canSuspend: System.canSuspend
            onDismissed: win.level = ""
            onSleepRequested: {
                win.level = ""
                System.suspend()
            }
        }

        Repeater {
            model: Notifications.banners

            NotificationCard {
                required property var model

                appName: model.appName
                summary: model.summary
                body: model.body
                iconSource: model.iconSource
                actions: model.actions
                hasDefault: model.hasDefault
                urgency: model.urgency
                time: model.time
                width: stack.width
                onActivated: Notifications.invoke(model.notificationId, "default")
                onActionClicked: key => Notifications.invoke(model.notificationId, key)
                onDismissed: Notifications.dismiss(model.notificationId)
                onHeld: held => Notifications.hold(model.notificationId, held)
            }
        }
    }
}
