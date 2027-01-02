import QtQuick
import Freesbee.UI

// Shows and hides a panel with a short transition: it fades in while growing
// from a little smaller (from its transformOrigin), and fades out. It owns
// the target's visible, opacity and scale:
//
//     QuickSettings { id: qs; transformOrigin: Item.TopRight }
//     Reveal { target: qs; shown: ShellState.topPanel === "quickSettings" }
//
// With Reduce motion (FreesbeeTheme.motionIn/Out at 0) it shows and hides at
// once. `busy` stays true while it is closing, so the window holding the
// panel can wait for it before it hides.
QtObject {
    id: reveal

    required property Item target
    property bool shown: false
    property int durationIn: FreesbeeTheme.motionIn
    property int durationOut: FreesbeeTheme.motionOut
    // The size it grows from.
    property real from: 0.97

    readonly property bool busy: shown || closing.running

    function show() {
        closing.stop()
        target.visible = true
        if (durationIn <= 0) {
            opening.stop()
            target.opacity = 1
            target.scale = 1
            return
        }
        // From where a close left it, or from nothing.
        if (target.opacity >= 1 || target.opacity <= 0) {
            target.opacity = 0
            target.scale = from
        }
        opening.restart()
    }

    function hide() {
        opening.stop()
        if (durationOut <= 0 || !target.visible) {
            closing.stop()
            target.visible = false
            target.opacity = 0
            return
        }
        closing.restart()
    }

    onShownChanged: shown ? show() : hide()

    Component.onCompleted: {
        target.visible = shown
        target.opacity = shown ? 1 : 0
        target.scale = 1
    }

    readonly property ParallelAnimation opening: ParallelAnimation {
        NumberAnimation {
            target: reveal.target
            property: "opacity"
            to: 1
            duration: reveal.durationIn
            easing.type: Easing.OutCubic
        }
        NumberAnimation {
            target: reveal.target
            property: "scale"
            to: 1
            duration: reveal.durationIn
            easing.type: Easing.OutCubic
        }
    }

    readonly property SequentialAnimation closing: SequentialAnimation {
        NumberAnimation {
            target: reveal.target
            property: "opacity"
            to: 0
            duration: reveal.durationOut
            easing.type: Easing.InCubic
        }
        ScriptAction {
            script: {
                reveal.target.visible = false
                reveal.target.scale = 1
            }
        }
    }
}
