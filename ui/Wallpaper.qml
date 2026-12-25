import QtQuick
import Freesbee.UI

// The desktop background: off-white in light mode and navy in dark mode, with
// the tagline in the center (Tagline). With a `source` it shows that image
// instead, cropped to fill.
// freesbee-shell shows it in the desktop window (Desktop.qml); Settings
// shows it small, as the wallpaper's preview.
Rectangle {
    id: root

    property url source: ""
    property bool dark: Theme.dark

    // freesbee's own art shows when there is no picture, or when it cannot be
    // read (moved, deleted).
    readonly property bool ownArt: source.toString() === "" || picture.status === Image.Error

    // True when the default art is drawn on the light background, so desktop
    // icons can switch their labels to dark text.
    readonly property bool light: !dark && ownArt

    color: dark ? FreesbeeTheme.navy : FreesbeeTheme.offWhite
    clip: true

    Tagline {
        anchors.fill: parent
        visible: root.ownArt
        dark: root.dark
    }

    Image {
        id: picture
        anchors.fill: parent
        visible: !root.ownArt
        source: root.source
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        sourceSize.width: root.width
    }
}
