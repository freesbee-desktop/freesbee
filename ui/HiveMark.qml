import QtQuick
import QtQuick.Shapes
import QtQuick.Window
import Freesbee.UI

// Freesbee's mark for the top bar: a hive cell, the shape the desktop's
// backdrop is drawn from, solid in the accent colour (navy in light mode,
// honey in dark). The bee itself is the mascot (LogoMark, Logo).
//
// Drawn on the pixel grid: 12×14 at 14 high, so the upright sides land on
// whole pixels. At 28 device pixels and up (14 at 2×) the corners are
// rounded by 1.5 grid units (3 device pixels at 2×), a honey cell; below
// that they stay sharp, as rounding at that size only blurs the cell.
Shape {
    id: mark

    property real size: 14                 // its height; the width follows
    property color color: Theme.primary

    readonly property bool rounded: size * Screen.devicePixelRatio >= 28
    // On the 14-high grid: the corner radius, and that grid's unit.
    readonly property real _r: rounded ? 1.5 : 0
    readonly property real _u: size / 14

    width: Math.round(size * 12 / 14)
    height: size
    antialiasing: true

    // Rounded corners: the cell inset by the radius, stroked twice the
    // radius wide with round joins, in its own colour.
    ShapePath {
        fillColor: mark.color
        strokeColor: mark.rounded ? mark.color : "transparent"
        strokeWidth: mark.rounded ? 2 * mark._r * mark._u : -1
        joinStyle: ShapePath.RoundJoin

        startX: 6 * mark._u
        startY: 1.15 * mark._r * mark._u
        PathLine { x: (12 - mark._r) * mark._u; y: (3.5 + 0.577 * mark._r) * mark._u }
        PathLine { x: (12 - mark._r) * mark._u; y: (10.5 - 0.577 * mark._r) * mark._u }
        PathLine { x: 6 * mark._u; y: (14 - 1.15 * mark._r) * mark._u }
        PathLine { x: mark._r * mark._u; y: (10.5 - 0.577 * mark._r) * mark._u }
        PathLine { x: mark._r * mark._u; y: (3.5 + 0.577 * mark._r) * mark._u }
        PathLine { x: 6 * mark._u; y: 1.15 * mark._r * mark._u }
    }
}
