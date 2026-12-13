import QtQuick
import Freesbee.UI

// Freesbee's wallpaper art: "A FreeBSD desktop, / made for FreeBSD." in the
// center, in the interface font, small and faded, so it reads as part of the
// background: noticed rather than shouted. The second line starts under the
// first line's last word, a stagger that makes the repeated "FreeBSD" rhyme.
// The bee sits to the left, about as tall as the two lines and softened, so
// it signs the tagline instead of competing with it.
Item {
    id: root

    property bool dark: Theme.dark
    readonly property var lines: [qsTr("A FreeBSD desktop,"), qsTr("made for FreeBSD.")]
    readonly property real fontSize: Math.max(14, Math.round(height * 0.025))

    // Where the second line starts: the first line without its last word.
    TextMetrics {
        id: lead
        font.family: Theme.fontFamily
        font.pixelSize: root.fontSize
        text: {
            const words = root.lines[0].split(" ")
            return words.slice(0, Math.max(0, words.length - 1)).join(" ") + " "
        }
    }

    // Bee and tagline, centered together.
    Row {
        anchors.centerIn: parent
        spacing: Math.round(root.fontSize * 1.1)

        Logo {
            size: Math.round(taglineText.height * 1.3)
            dark: root.dark
            opacity: 0.8
            anchors.verticalCenter: parent.verticalCenter
        }

        // The Item takes the staggered lines' full width.
        Item {
            id: taglineText
            anchors.verticalCenter: parent.verticalCenter
            width: column.childrenRect.width
            height: column.childrenRect.height

            Column {
                id: column
                spacing: Math.round(root.fontSize * 0.35)

                Repeater {
                    model: root.lines

                    Text {
                        required property string modelData
                        required property int index

                        x: index * lead.advanceWidth
                        text: modelData
                        font.family: Theme.fontFamily
                        font.pixelSize: root.fontSize
                        color: root.dark ? FreesbeeTheme.offWhite : FreesbeeTheme.navy
                        opacity: root.dark ? 0.35 : 0.4
                    }
                }
            }
        }
    }
}
