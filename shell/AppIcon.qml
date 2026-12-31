import QtQuick
import QtQuick.Effects
import QtQuick.Window
import Freesbee.UI

// An app's icon, in one shape for every app:
// - Freesbee's own (plate false) draw their navy plate themselves.
// - Any other app's icon is set at 74% on a neutral plate, or, when it is
//   already a square (square), drawn full size and clipped to the plate's
//   corners.
// - Without an image (none, or not loaded yet) a Freesbee app is its navy
//   plate with a white glyph (icon), and any other app a quiet stand-in:
//   the neutral plate with the glyph in the secondary text colour.
// In dark mode the navy plate is a step lighter (FreesbeeTheme.plate), and a
// light rim and a lit top edge keep the plate apart from the dark grid and
// bar.
Item {
    id: root

    property string icon: ""
    property url source: ""
    property real size: 40
    property bool plate: true
    property bool square: false

    // A loading image is not there yet: the stand-in shows until it is.
    readonly property bool hasImage: source.toString() !== "" && image.status === Image.Ready
    // A square icon is clipped by a shader, which Qt's software renderer
    // does not run: there it goes on the plate like the rest.
    readonly property bool _clip: plate && square && GraphicsInfo.api !== GraphicsInfo.Software
    // Whether the image sits on the neutral plate; never hasImage, which
    // would reload the image as its size changes.
    readonly property bool _inset: plate && !_clip
    readonly property real _radius: Math.round(size * 0.25)

    width: size
    height: size

    Rectangle {
        anchors.fill: parent
        radius: root._radius
        visible: root._inset || !root.hasImage
        color: root.plate ? (Theme.dark ? Theme.surfaceVariant : Theme.surface) : FreesbeeTheme.plate
    }

    Icon {
        anchors.centerIn: parent
        visible: !root.hasImage
        name: root.icon
        size: Math.round(root.size * (root.plate ? 0.5 : 0.55))
        color: root.plate ? Theme.textSecondary : "#FFFFFF"
    }

    Image {
        id: image
        anchors.centerIn: parent
        width: root._inset ? Math.round(root.size * 0.74) : root.size
        height: width
        visible: root.hasImage
        // A Freesbee icon in dark mode, with its plate a step lighter
        // (FreesbeeTheme.plate).
        source: !root.plate && Theme.dark && root.source.toString().endsWith(".svg")
            ? "image://freesbee-plate/" + encodeURIComponent(root.source.toString())
            : root.source
        sourceSize.width: Math.ceil(width * Screen.devicePixelRatio)
        sourceSize.height: Math.ceil(height * Screen.devicePixelRatio)
        fillMode: Image.PreserveAspectFit
        asynchronous: true
        smooth: true
        mipmap: true

        layer.enabled: root._clip
        layer.effect: MultiEffect {
            maskEnabled: true
            maskSource: mask
            maskThresholdMin: 0.5
            maskSpreadAtMin: 1.0
        }
    }

    Rectangle {
        id: mask
        width: root.size
        height: root.size
        radius: root._radius
        visible: false
        layer.enabled: root._clip
        layer.smooth: true
    }

    // The edge: a hairline round a neutral plate in light mode (white on
    // white needs one), a light rim round every plate in dark mode.
    Rectangle {
        anchors.fill: parent
        radius: root._radius
        color: "transparent"
        border.width: 1
        border.color: Theme.dark ? Qt.rgba(1, 1, 1, 0.14) : FreesbeeTheme.edge
        visible: Theme.dark || root.plate
        enabled: false
    }

    LitEdge {
        cornerRadius: root._radius
    }
}
