pragma ComponentBehavior: Bound
import QtQuick
import Freesbee.UI

// Layered soft elevation shadow for windows, menus, popovers and banners.
// Uses nested translucent rings (contact shadow + downward key shadow) rather
// than a GPU shader so it renders identically on hardware, software rendering
// and offscreen previews. Place as a child of a non-clipped surface with z: -1,
// or set `target` to a sibling Item.
Item {
    id: root

    property Item target: parent
    // 1 = banner / menu, 2 = popover / panel, 3 = floating window / dialog
    property int level: 2
    property real radius: 12
    property real opacityScale: 1.0

    readonly property int _keyRings: level >= 3 ? 16 : (level === 2 ? 13 : 10)
    readonly property real _keyStep: level >= 3 ? 1.85 : (level === 2 ? 1.55 : 1.25)
    readonly property real _keyOffsetY: level >= 3 ? 10 : (level === 2 ? 6 : 4)
    readonly property real _keyAlpha: {
        const darkBase = level >= 3 ? 0.068 : (level === 2 ? 0.058 : 0.048)
        // Windows and dialogs in light mode: 15% under the scale (0.024). A
        // big surface casts a lot of shadow, and should not outweigh the
        // menus and popovers above it. Dark mode keeps the scale: there the
        // shadow is already the weakest cue.
        const lightBase = level >= 3 ? 0.0204 : (level === 2 ? 0.020 : 0.016)
        return (Theme.dark ? darkBase : lightBase) * root.opacityScale
    }
    readonly property real _contactAlpha: (Theme.dark ? 0.14 : 0.045) * root.opacityScale
    readonly property color _shadowColor: Theme.dark ? "#03070D" : "#0E1A27"

    x: target && target !== parent ? target.x : 0
    y: target && target !== parent ? target.y : 0
    width: target ? target.width : 0
    height: target ? target.height : 0
    scale: target && target !== parent ? target.scale : 1
    z: -1
    enabled: false

    // Tight contact shadow directly beneath the surface edge
    Repeater {
        model: 3

        Rectangle {
            required property int index
            readonly property real grow: (index + 1) * 0.9
            x: -grow
            y: -grow + 1.5
            width: root.width + grow * 2
            height: root.height + grow * 2
            radius: root.radius + grow
            color: root._shadowColor
            opacity: root._contactAlpha * (1 - index / 3.2)
        }
    }

    // Soft downward-offset ambient/key shadow
    Repeater {
        model: root._keyRings

        Rectangle {
            required property int index
            readonly property real t: (index + 1) / root._keyRings
            readonly property real grow: (index + 1) * root._keyStep
            readonly property real falloff: (1 - t) * (1 - t)
            x: -grow
            y: -grow + root._keyOffsetY * (0.45 + 0.55 * t)
            width: root.width + grow * 2
            height: root.height + grow * 2
            radius: root.radius + grow
            color: root._shadowColor
            opacity: root._keyAlpha * falloff
        }
    }
}
