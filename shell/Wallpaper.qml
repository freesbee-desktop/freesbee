import QtQuick
import Freesbee.UI

// The desktop background: off-white in light mode and navy in dark mode, with
// the tagline in the center (Tagline). With a `source` it shows that image
// instead, cropped to fill.
// freesbee-shell shows it in the desktop window (Desktop.qml).
// TODO: read `source` from the user's settings (Settings → Appearance).
Rectangle {
    id: root

    property url source: ""
    property bool dark: Theme.dark

    // True when the default art is drawn on the light background, so desktop
    // icons can switch their labels to dark text.
    readonly property bool light: !dark && source.toString() === ""

    color: dark ? FreesbeeTheme.navy : FreesbeeTheme.offWhite
    clip: true

    Tagline {
        anchors.fill: parent
        visible: root.source.toString() === ""
        dark: root.dark
    }

    Image {
        anchors.fill: parent
        visible: root.source.toString() !== ""
        source: root.source
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        sourceSize.width: root.width
    }
}
