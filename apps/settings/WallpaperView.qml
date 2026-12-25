import QtQuick
import Freesbee.UI

// The wallpaper as the desktop shows it, at any size: drawn at a screen's
// size and scaled down, so the tagline keeps its proportions in a thumbnail.
Item {
    id: view

    property url source: ""

    clip: true

    Wallpaper {
        width: 1440
        height: 900
        source: view.source
        transformOrigin: Item.TopLeft
        scale: Math.max(view.width / width, view.height / height)
    }
}
