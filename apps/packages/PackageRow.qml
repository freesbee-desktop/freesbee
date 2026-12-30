import QtQuick
import QtQuick.Layouts
import Freesbee.UI

// A package in a list (search results, installed): icon, name, description,
// version, and a mark when installed.
Rectangle {
    id: root

    property var entry: ({})

    signal clicked()

    width: parent ? parent.width : 0
    height: 56
    radius: Theme.radiusSm
    color: hover.hovered ? Theme.hover : "transparent"

    Accessible.role: Accessible.Button
    Accessible.name: (entry.title ?? "") + ", " + (entry.summary ?? "")

    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
    TapHandler { onTapped: root.clicked() }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: Theme.sp2
        anchors.rightMargin: Theme.sp3
        spacing: Theme.sp3

        PackageIcon {
            size: 32
            iconSource: root.entry.iconSource ?? ""
            glyph: root.entry.glyph ?? ""
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 1

            Text {
                Layout.fillWidth: true
                text: root.entry.title !== root.entry.name ? qsTr("%1 (%2)").arg(root.entry.title).arg(root.entry.name)
                                                           : (root.entry.name ?? "")
                elide: Text.ElideRight
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                font.weight: Font.Medium
            }
            Text {
                Layout.fillWidth: true
                text: root.entry.summary ?? ""
                elide: Text.ElideRight
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textXs
            }
        }
        Text {
            text: root.entry.installed ? root.entry.installedVersion : (root.entry.version ?? "")
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textXs
        }
        Icon {
            visible: root.entry.installed === true
            name: Icons.checkCircle
            size: FreesbeeTheme.iconSm
            color: Theme.success
            Accessible.name: qsTr("Installed")
        }
    }
}
