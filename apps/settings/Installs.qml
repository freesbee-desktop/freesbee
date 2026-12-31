pragma Singleton
import QtQuick
import Freesbee.Settings
import Freesbee.Helper

// An update being installed, for as long as Settings runs: the Updates page
// comes and goes with the sidebar, and the window can be closed meanwhile
// (Main.qml keeps Settings running, hidden, until it ends). When it ends,
// one notification says so and names the boot environment kept before it,
// which Settings → Updates can boot if something went wrong.
QtObject {
    id: installs

    property bool installing: false
    // Shown while the window is open; a failure in a hidden Settings is told
    // in the notification.
    property bool windowShown: true

    signal ended()

    function start() {
        installing = true
        SystemHelper.run("updates.install")
    }

    property Connections helper: Connections {
        target: SystemHelper
        function onFinished(op, ok, error, data) {
            if (op !== "updates.install" || !installs.installing)
                return
            installs.installing = false
            if (ok) {
                const kept = data.bootEnvironment
                    ? qsTr("The system as it was before is kept as %1. If something went wrong, boot into it from Settings → Updates.").arg(data.bootEnvironment)
                    : ""
                const restart = data.restart ? qsTr("FreeBSD itself was updated: restart to finish.") : ""
                SettingsSystem.notify(qsTr("Updates installed"), [restart, kept].filter(t => t !== "").join("\n"))
            } else if (!installs.windowShown && error !== qsTr("Cancelled.")) {
                SettingsSystem.notify(qsTr("Updates could not be installed"), error, true)
            }
            installs.ended()
        }
    }
}
