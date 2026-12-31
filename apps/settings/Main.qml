import QtQuick
import Freesbee.UI
import Freesbee.Settings

FreesbeeWindow {
    id: window

    width: 820
    height: 580
    minimumWidth: 640
    minimumHeight: 420
    visible: true
    title: view.title
    menus: view.menus
    helpPage: "settings"
    appName: qsTr("Settings")

    SettingsView {
        id: view
        anchors.fill: parent
        onCloseRequested: window.close()
    }

    // Closed during an update: hidden, not quit, so the install's end still
    // has somewhere to go (Installs: a notification). Opened again meanwhile,
    // the same window comes back.
    onClosing: close => {
        if (Installs.installing) {
            close.accepted = false
            Installs.windowShown = false
            window.hide()
        }
    }
    Connections {
        target: Installs
        function onEnded() {
            if (!window.visible)
                Qt.quit()
        }
    }
    Connections {
        target: AppInstance
        function onOpened() {
            if (!window.visible) {
                Installs.windowShown = true
                window.show()
                window.requestActivate()
            }
        }
    }
}
