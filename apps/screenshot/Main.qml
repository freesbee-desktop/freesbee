pragma ComponentBehavior: Bound
import QtQuick
import Freesbee.UI
import Freesbee.Screenshot

// freesbee-screenshot's stages: the toolbar, the region selection (one
// overlay per screen, over a still picture of it), the window picker, and
// busy while the picture is taken and saved (no window shows then, so none
// ends up in the picture).
QtObject {
    id: root

    // "toolbar", "select", "pick" or "busy"
    property string stage: ""
    // Started from the toolbar: its timer applies.
    property bool fromToolbar: false

    function captureScreens() {
        stage = "busy"
        Screenshot.captureScreens(fromToolbar)
    }

    function select() {
        // The still picture comes first, with nothing of ours on the screen.
        stage = "busy"
        freezeTimer.start()
    }

    function pick() {
        stage = "busy"
        pickTimer.start()
    }

    property Timer freezeTimer: Timer {
        interval: root.fromToolbar ? 300 : 0
        onTriggered: root.stage = Screenshot.freeze() ? "select" : "busy"
    }

    property Timer pickTimer: Timer {
        interval: root.fromToolbar ? 300 : 0
        onTriggered: {
            Screenshot.loadWindows()
            root.stage = "pick"
        }
    }

    property Connections done: Connections {
        target: Screenshot
        function onFinished() { root.stage = "busy" }
    }

    property Toolbar toolbar: Toolbar {
        shown: root.stage === "toolbar"
        onCaptureScreens: { root.fromToolbar = true; root.captureScreens() }
        onSelect: { root.fromToolbar = true; root.select() }
        onPick: { root.fromToolbar = true; root.pick() }
        onClosed: Screenshot.quit()
    }

    property Instantiator overlays: Instantiator {
        active: root.stage === "select"
        model: Qt.application.screens
        delegate: SelectionOverlay {
            required property var modelData
            target: modelData
            onCancelled: Screenshot.quit()
            onChosen: (area, view) => {
                root.stage = "busy"
                Screenshot.captureRegion(modelData.name, area, view, root.fromToolbar)
            }
        }
    }

    property Instantiator picker: Instantiator {
        active: root.stage === "pick"
        model: 1
        delegate: WindowPicker {
            target: Qt.application.screens[0]
            onCancelled: Screenshot.quit()
            onChosen: index => {
                root.stage = "busy"
                Screenshot.captureWindow(index, root.fromToolbar)
            }
        }
    }

    Component.onCompleted: {
        FreesbeeTheme.apply()
        switch (Screenshot.mode) {
        case "screen": captureScreens(); break
        case "region": select(); break
        case "window": pick(); break
        default: stage = "toolbar"
        }
    }
}
