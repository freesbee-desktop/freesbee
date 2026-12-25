pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic as QQC
import Freesbee.UI
import Freesbee.Settings

// A sheet to pick a keyboard layout: a search field and a scrolling list.
// Click a layout (or press Enter for the first match) to add it.
// (Mahina's ComboBox has no scrolling and finds clicked items by object
// identity, which fails for long generated lists; see notes: settings.)
QQC.Popup {
    id: picker

    signal picked(string layout, string variant)

    parent: QQC.Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(420, parent ? parent.width - 40 : 420)
    height: Math.min(460, parent ? parent.height - 40 : 460)
    modal: true
    dim: true
    padding: Theme.sp4
    closePolicy: QQC.Popup.CloseOnEscape | QQC.Popup.CloseOnPressOutside

    readonly property var matches: {
        const q = search.text.trim().toLowerCase()
        if (q === "")
            return KeyboardLayouts.all
        return KeyboardLayouts.all.filter(l => l.name.toLowerCase().indexOf(q) >= 0
                                               || l.id.toLowerCase() === q)
    }

    function choose(item) {
        picker.picked(item.layout, item.variant)
        picker.close()
    }

    onOpened: {
        search.text = ""
        list.positionViewAtBeginning()
        search.forceActiveFocus()
    }

    background: Rectangle {
        color: Theme.surface
        radius: Theme.radiusLg
        border.color: Theme.border
    }

    QQC.Overlay.modal: Rectangle { color: Theme.overlay }

    contentItem: Column {
        spacing: Theme.sp3

        Text {
            text: qsTr("Add a Keyboard Layout")
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textBase
            font.weight: Font.DemiBold
        }

        Input {
            id: search
            width: parent.width
            placeholderText: qsTr("Search: language or country")
            Keys.onReturnPressed: if (picker.matches.length > 0) picker.choose(picker.matches[0])
            Keys.onEnterPressed: if (picker.matches.length > 0) picker.choose(picker.matches[0])
            Keys.onDownPressed: { list.forceActiveFocus(); list.currentIndex = 0 }
        }

        Rectangle {
            width: parent.width
            height: parent.height - y
            radius: Theme.radiusMd
            color: Theme.background
            border.color: Theme.border
            clip: true

            ListView {
                id: list
                anchors { fill: parent; margins: 1 }
                model: picker.matches
                boundsBehavior: Flickable.StopAtBounds
                keyNavigationEnabled: true
                QQC.ScrollBar.vertical: QQC.ScrollBar { policy: QQC.ScrollBar.AsNeeded }

                Keys.onReturnPressed: if (currentIndex >= 0) picker.choose(picker.matches[currentIndex])
                Keys.onEnterPressed: if (currentIndex >= 0) picker.choose(picker.matches[currentIndex])

                delegate: Rectangle {
                    id: row

                    required property var modelData
                    required property int index

                    width: ListView.view.width
                    height: 32
                    color: ListView.isCurrentItem && list.activeFocus ? Theme.primarySubtle
                         : hover.hovered ? Theme.hover : "transparent"

                    Accessible.role: Accessible.ListItem
                    Accessible.name: modelData.name

                    Text {
                        anchors { left: parent.left; right: parent.right; leftMargin: Theme.sp3
                                  rightMargin: Theme.sp3; verticalCenter: parent.verticalCenter }
                        text: row.modelData.name
                        elide: Text.ElideRight
                        color: Theme.textPrimary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                    }

                    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: picker.choose(row.modelData) }
                }

                Text {
                    visible: list.count === 0
                    anchors.centerIn: parent
                    text: qsTr("No layouts match")
                    color: Theme.textDisabled
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                }
            }
        }
    }
}
