pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic as QQC
import Freesbee.UI
import Freesbee.Settings

// A sheet to pick the time zone, like LayoutPicker: a search field and a
// scrolling list of cities. Click one (or press Enter for the first match).
QQC.Popup {
    id: picker

    signal picked(string zone)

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
            return DateTimeSettings.zones
        return DateTimeSettings.zones.filter(z => z.label.toLowerCase().indexOf(q) >= 0
                                                 || z.id.toLowerCase().indexOf(q) >= 0)
    }

    // The list only has its height some frames after opening: the current
    // zone is centered once it does.
    property bool centerPending: false

    function centerCurrent() {
        if (!centerPending || list.height < 100)
            return
        centerPending = false
        const at = DateTimeSettings.zones.findIndex(z => z.id === DateTimeSettings.zone)
        if (at >= 0)
            list.positionViewAtIndex(at, ListView.Center)
        else
            list.positionViewAtBeginning()
    }

    function choose(item) {
        picker.picked(item.id)
        picker.close()
    }

    onOpened: {
        search.text = ""
        picker.centerPending = true
        picker.centerCurrent()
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
            text: qsTr("Time Zone")
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textBase
            font.weight: Font.DemiBold
        }

        Input {
            id: search
            width: parent.width
            placeholderText: qsTr("Search: city, country or region")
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
                onHeightChanged: picker.centerCurrent()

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
                    Accessible.name: modelData.label

                    Text {
                        anchors { left: parent.left; right: parent.right; leftMargin: Theme.sp3
                                  rightMargin: Theme.sp3; verticalCenter: parent.verticalCenter }
                        rightPadding: 24
                        text: row.modelData.label
                        elide: Text.ElideRight
                        color: Theme.textPrimary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                    }

                    Icon {
                        visible: row.modelData.id === DateTimeSettings.zone
                        anchors { right: parent.right; rightMargin: Theme.sp3; verticalCenter: parent.verticalCenter }
                        name: Icons.check
                        size: FreesbeeTheme.iconSm
                        color: Theme.primary
                    }

                    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: picker.choose(row.modelData) }
                }

                Text {
                    visible: list.count === 0
                    anchors.centerIn: parent
                    text: qsTr("No time zones match")
                    color: Theme.textDisabled
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                }
            }
        }
    }
}
