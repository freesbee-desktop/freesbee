import QtQuick
import QtQuick.Window
import Freesbee.UI

// A folder, a file or the trash: what is not an app, so has no plate.
// - A folder is soft honey; a user folder (Home, Documents...) full honey
//   with its emblem (emblem, a Phosphor glyph) in navy on the front.
// - A file is a white sheet with its type's glyph (glyph) and a badge in the
//   type's colour (badgeColor) with its extension (badge). Drawn for the
//   desktop's 54 px; under 32 px a badge cannot be read.
// - The trash is a grey bin with a honey lid, lifted when it holds something.
Item {
    id: root

    enum Kind { Folder, File, Trash }

    property int kind: PlaceIcon.Kind.Folder
    property real size: 54
    property string emblem: ""
    property string glyph: ""
    property string badge: ""
    property color badgeColor: "#4A5462"
    property bool full: false

    readonly property string _art: "qrc:/qt/qml/Freesbee/Shell/desktop-icons/"
    readonly property real _u: size / 64

    width: size
    height: size

    Image {
        anchors.fill: parent
        source: root._art + (root.kind === PlaceIcon.Kind.File ? "document.svg"
                             : root.kind === PlaceIcon.Kind.Trash ? (root.full ? "trash-full.svg" : "trash.svg")
                             : root.emblem !== "" ? "folder-place.svg" : "folder.svg")
        sourceSize.width: Math.ceil(root.size * Screen.devicePixelRatio)
        sourceSize.height: Math.ceil(root.size * Screen.devicePixelRatio)
        smooth: true
    }

    // A folder's emblem, on the middle of its front.
    Icon {
        visible: root.kind === PlaceIcon.Kind.Folder && root.emblem !== ""
        name: root.emblem
        size: Math.round(root.size * 0.30)
        weight: Icon.Weight.Bold
        color: FreesbeeTheme.navy
        x: Math.round((root.size - width) / 2)
        y: Math.round(root.size * 0.59 - height / 2)
    }

    // A file's type: the glyph, then the badge.
    Icon {
        visible: root.kind === PlaceIcon.Kind.File && root.glyph !== ""
        name: root.glyph
        size: Math.round(root.size * 0.36)
        color: FreesbeeTheme.navy
        x: Math.round(root.size * 0.5 - width / 2)
        y: Math.round(root.size * 0.44 - height / 2)
    }

    Rectangle {
        visible: root.kind === PlaceIcon.Kind.File && root.badge !== ""
        x: Math.round(7 * root._u)
        y: Math.round(42 * root._u)
        width: Math.round(34 * root._u)
        height: Math.round(13 * root._u)
        radius: Math.round(3 * root._u)
        color: root.badgeColor

        Text {
            anchors.centerIn: parent
            text: root.badge
            font.family: Theme.fontFamily
            font.pixelSize: Math.max(7, Math.round(9 * root._u))
            font.weight: Font.ExtraBold
            color: "#FFFFFF"
        }
    }
}
