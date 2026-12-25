import QtQuick
import QtQuick.Layouts
import Freesbee.UI

// A featured app on Discover: icon, name, what it is, and Get (or Open, once
// installed). A click elsewhere opens its page.
Rectangle {
    id: root

    property var app: ({})

    signal clicked()
    signal getClicked()
    signal openClicked()

    implicitHeight: 76
    radius: Theme.radiusLg
    color: hover.hovered ? Theme.hover : Theme.surface
    border.color: Theme.border

    Accessible.role: Accessible.Button
    Accessible.name: (app.title ?? "") + ", " + (app.summary ?? "")

    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
    TapHandler { onTapped: root.clicked() }

    RowLayout {
        anchors.fill: parent
        anchors.margins: Theme.sp3
        spacing: Theme.sp3

        PackageIcon {
            size: 44
            iconSource: root.app.iconSource ?? ""
            glyph: root.app.glyph ?? ""
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Text {
                Layout.fillWidth: true
                text: root.app.title ?? ""
                elide: Text.ElideRight
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                font.weight: Font.DemiBold
            }
            Text {
                Layout.fillWidth: true
                text: root.app.summary ?? ""
                elide: Text.ElideRight
                maximumLineCount: 2
                wrapMode: Text.Wrap
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textXs
            }
        }
        Button {
            text: root.app.installed ? (root.app.hasApp ? qsTr("Open") : qsTr("Installed")) : qsTr("Get")
            enabled: !root.app.installed || root.app.hasApp
            variant: root.app.installed ? Button.Variant.Outlined : Button.Variant.Tonal
            size: Button.Size.Sm
            onClicked: root.app.installed ? root.openClicked() : root.getClicked()
        }
    }
}
