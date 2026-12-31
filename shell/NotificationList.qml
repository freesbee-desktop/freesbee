import QtQuick
import QtQuick.Controls.Basic as QQC
import Freesbee.UI

// The notification center, under the calendar: notifications that came and
// were not dismissed, newest first (at most 50; they do not outlive the
// session). Clear removes them all.
Rectangle {
    id: root

    property var model: null
    property int maxHeight: 420

    signal activated(int id)
    signal actionClicked(int id, string key)
    signal dismissed(int id)
    signal cleared()

    width: 300
    height: header.height + Math.min(list.contentHeight, maxHeight) + 28 + (empty.visible ? empty.height : 0)
    // The same surface as the calendar above it and quick settings.
    radius: 14
    color: FreesbeeTheme.raised
    border.color: FreesbeeTheme.edge
    border.width: 1

    ElevationShadow {
        level: 2
        radius: root.radius
    }

    LitEdge {
        cornerRadius: root.radius
    }

    Accessible.role: Accessible.List
    Accessible.name: qsTr("Notifications")

    Item {
        id: header
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
        height: 28

        Text {
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Notifications")
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textBase
            font.weight: Font.DemiBold
            color: Theme.textPrimary
        }
        Button {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            visible: list.count > 0
            text: qsTr("Clear")
            variant: Button.Variant.Ghost
            size: Button.Size.Sm
            onClicked: root.cleared()
        }
    }

    Text {
        id: empty
        visible: list.count === 0
        anchors { left: parent.left; right: parent.right; top: header.bottom; margins: 14 }
        height: 36
        verticalAlignment: Text.AlignVCenter
        text: Notifications.doNotDisturb ? qsTr("No notifications · Do Not Disturb is on") : qsTr("No notifications")
        color: Theme.textSecondary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.textSm
    }

    ListView {
        id: list
        anchors { left: parent.left; right: parent.right; top: header.bottom; margins: 14; topMargin: 8 }
        height: Math.min(contentHeight, root.maxHeight)
        clip: true
        spacing: Theme.sp2
        model: root.model
        interactive: contentHeight > height
        QQC.ScrollBar.vertical: QQC.ScrollBar { policy: list.interactive ? QQC.ScrollBar.AsNeeded : QQC.ScrollBar.AlwaysOff }

        delegate: NotificationCard {
            required property var model

            width: list.width
            compact: true
            appName: model.appName
            summary: model.summary
            body: model.body
            iconSource: model.iconSource
            actions: model.actions ?? []
            hasDefault: model.hasDefault
            urgency: model.urgency
            time: model.time
            onActivated: root.activated(model.notificationId)
            onActionClicked: key => root.actionClicked(model.notificationId, key)
            onDismissed: root.dismissed(model.notificationId)
        }
    }
}
