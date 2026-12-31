import QtQuick
import QtQuick.Layouts
import Freesbee.UI

// One notification: the app's icon, its name and the time, the summary and
// body, and up to three action buttons. A banner under the top bar, or an
// entry in the notification center (compact: smaller, no shadow look).
// Clicking it runs the app's default action, when there is one.
Rectangle {
    id: root

    property string appName: ""
    property string summary: ""
    property string body: ""
    property string iconSource: ""
    property var actions: []
    property bool hasDefault: false
    property int urgency: 1
    property date time: new Date()
    property bool compact: false

    signal activated()                 // a click on the notification
    signal actionClicked(string key)
    signal dismissed()
    signal held(bool held)             // the mouse is over it: it waits

    readonly property bool critical: urgency === 2

    width: 360
    height: content.implicitHeight + (compact ? Theme.sp3 : Theme.sp4) * 2
    radius: Theme.radiusLg
    // A banner floats on its own; in the center (compact) it is a group on
    // the panel, as in quick settings, with a border only when critical.
    color: hover.hovered && hasDefault ? Theme.hover : compact ? Theme.surfaceVariant : FreesbeeTheme.raised
    border.color: critical ? Theme.error : FreesbeeTheme.edge
    border.width: compact && !critical ? 0 : 1

    ElevationShadow {
        visible: !root.compact
        level: 1
        radius: root.radius
    }

    LitEdge {
        visible: Theme.dark && !root.compact
        cornerRadius: root.radius
    }

    Accessible.role: Accessible.AlertMessage
    Accessible.name: (appName !== "" ? appName + ": " : "") + summary + (body !== "" ? ". " + body : "")

    HoverHandler {
        id: hover
        onHoveredChanged: root.held(hovered)
    }
    TapHandler {
        enabled: root.hasDefault
        onTapped: root.activated()
    }

    RowLayout {
        id: content

        anchors {
            left: parent.left; right: parent.right; top: parent.top
            margins: root.compact ? Theme.sp3 : Theme.sp4
        }
        spacing: Theme.sp3

        Item {
            Layout.alignment: Qt.AlignTop
            implicitWidth: 36
            implicitHeight: 36

            Image {
                id: icon
                anchors.fill: parent
                visible: status === Image.Ready
                source: root.iconSource
                sourceSize: Qt.size(72, 72)
                fillMode: Image.PreserveAspectFit
                smooth: true
                asynchronous: true
            }
            Rectangle {
                anchors.fill: parent
                visible: !icon.visible
                radius: 18
                color: root.critical ? Theme.errorSubtle : Theme.surfaceVariant

                Icon {
                    anchors.centerIn: parent
                    name: root.critical ? Icons.warning : Icons.bell
                    size: FreesbeeTheme.iconMd
                    color: root.critical ? Theme.error : Theme.textSecondary
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.sp2

                Text {
                    Layout.fillWidth: true
                    text: root.appName
                    visible: text !== ""
                    elide: Text.ElideRight
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textXs
                }
                Text {
                    text: root.time.toLocaleTimeString(Qt.locale(), Locale.ShortFormat)
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textXs
                }
            }
            Text {
                Layout.fillWidth: true
                text: root.summary
                visible: text !== ""
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
                textFormat: Text.PlainText
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                font.weight: Font.DemiBold
            }
            Text {
                Layout.fillWidth: true
                text: root.body
                visible: text !== ""
                wrapMode: Text.Wrap
                maximumLineCount: root.compact ? 3 : 5
                elide: Text.ElideRight
                textFormat: Text.PlainText
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
            }
            Flow {
                Layout.fillWidth: true
                Layout.topMargin: Theme.sp2
                visible: root.actions.length > 0
                spacing: Theme.sp2

                Repeater {
                    model: root.actions

                    Button {
                        required property var modelData
                        text: modelData.label
                        variant: Button.Variant.Outlined
                        size: Button.Size.Sm
                        onClicked: root.actionClicked(modelData.key)
                    }
                }
            }
        }

        Button {
            Layout.alignment: Qt.AlignTop
            iconName: Icons.x
            iconOnly: true
            variant: Button.Variant.Ghost
            size: Button.Size.Sm
            Accessible.name: qsTr("Dismiss")
            onClicked: root.dismissed()
        }
    }
}
