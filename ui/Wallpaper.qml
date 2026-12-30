import QtQuick
import QtQuick.Window
import Freesbee.UI

// The desktop background: Freesbee's built-in 4K signature wallpaper pair
// (light and dark), falling back to the centered Tagline if the files are
// missing. With a custom `source` it shows that image instead, cropped to fill.
// freesbee-shell shows it in the desktop window (Desktop.qml); Settings
// shows it small, as the wallpaper's preview.
Rectangle {
    id: root

    property url source: ""
    property bool dark: Theme.dark

    readonly property bool hasUserSource: source.toString() !== ""
    readonly property url defaultSource: dark
        ? FreesbeeSettings.defaultWallpaperDarkUrl
        : FreesbeeSettings.defaultWallpaperLightUrl
    readonly property bool userBroken: hasUserSource && userPicture.status === Image.Error
    readonly property bool showingUserPicture: hasUserSource && !userBroken
    readonly property bool showingDefaultPicture: !showingUserPicture
        && defaultSource.toString() !== ""
        && defaultPicture.status !== Image.Error

    // True only when falling back to the Tagline text art (no picture loaded).
    readonly property bool ownArt: !showingUserPicture && !showingDefaultPicture

    // True when Freesbee's light background is shown, so desktop icons switch
    // their labels to dark ink.
    readonly property bool light: !dark && !showingUserPicture

    readonly property int decodeWidth: Math.max(1, Math.ceil(root.width * Screen.devicePixelRatio))

    color: dark ? FreesbeeTheme.navy : FreesbeeTheme.offWhite
    clip: true

    Tagline {
        anchors.fill: parent
        visible: root.ownArt
        dark: root.dark
    }

    Image {
        id: defaultPicture
        anchors.fill: parent
        visible: root.showingDefaultPicture
        source: root.defaultSource
        fillMode: Image.PreserveAspectCrop
        smooth: true
        asynchronous: true
        sourceSize.width: root.decodeWidth
    }

    Image {
        id: userPicture
        anchors.fill: parent
        visible: root.showingUserPicture
        source: root.source
        fillMode: Image.PreserveAspectCrop
        smooth: true
        asynchronous: true
        sourceSize.width: root.decodeWidth
    }
}
