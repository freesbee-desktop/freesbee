pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic as QQC
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Helper
import Freesbee.Packages

// One package: what it is, Install or Open and Remove, the facts (version,
// size, license, website) and, while pkg works on it, pkg's own output.
Item {
    id: page

    property var info: ({})
    // From PackagesView: the operation running, if any.
    property var operation: null

    signal back()
    signal installRequested()
    signal removeRequested()

    readonly property bool working: operation && operation.name === info.name && operation.state !== ""
    readonly property bool running: working && (operation.state === "planning" || operation.state === "running")

    component Fact: RowLayout {
        property string label: ""
        property string value: ""
        property string link: ""
        visible: value !== ""
        Layout.fillWidth: true
        spacing: Theme.sp3

        Text {
            Layout.preferredWidth: 110
            text: parent.label
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
        }
        Text {
            Layout.fillWidth: true
            text: parent.value
            wrapMode: Text.WrapAnywhere
            textFormat: Text.PlainText
            color: parent.link !== "" ? Theme.info : Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm

            HoverHandler { enabled: parent.parent.link !== ""; cursorShape: Qt.PointingHandCursor }
            TapHandler {
                enabled: parent.parent.link !== ""
                onTapped: Qt.openUrlExternally(parent.parent.link)
            }
        }
    }

    Flickable {
        id: flick
        anchors.fill: parent
        contentHeight: column.height + Theme.sp6 * 2
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        QQC.ScrollBar.vertical: QQC.ScrollBar {}

        ColumnLayout {
            id: column
            x: Theme.sp6
            y: Theme.sp4
            width: Math.min(flick.width - Theme.sp6 * 2, 760)
            spacing: Theme.sp4

            Button {
                text: qsTr("Back")
                iconName: Icons.caretLeft
                variant: Button.Variant.Ghost
                size: Button.Size.Sm
                onClicked: page.back()
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.sp4

                PackageIcon {
                    size: 72
                    iconSource: page.info.iconSource ?? ""
                    glyph: page.info.glyph ?? ""
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: Theme.sp1

                    Text {
                        Layout.fillWidth: true
                        text: page.info.title ?? ""
                        elide: Text.ElideRight
                        color: Theme.textPrimary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textXl
                        font.weight: Font.DemiBold
                    }
                    Text {
                        Layout.fillWidth: true
                        text: page.info.summary ?? ""
                        wrapMode: Text.Wrap
                        color: Theme.textSecondary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                    }
                }
                Row {
                    spacing: Theme.sp2

                    Spinner {
                        visible: page.running
                        size: 20
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    Button {
                        visible: !page.info.installed
                        text: qsTr("Install")
                        enabled: !page.running && SystemHelper.available
                        onClicked: page.installRequested()
                    }
                    Button {
                        visible: page.info.installed === true && page.info.hasApp === true
                        text: qsTr("Open")
                        onClicked: Packages.open(page.info.name)
                    }
                    Button {
                        visible: page.info.installed === true
                        text: qsTr("Remove…")
                        variant: Button.Variant.Outlined
                        enabled: !page.running && SystemHelper.available
                        onClicked: page.removeRequested()
                    }
                }
            }

            // Why nothing can be installed right now, or how it went.
            Rectangle {
                id: notice
                readonly property string text: !SystemHelper.available
                    ? qsTr("Installing and removing go through the system helper, which is not running. As root: sysrc freesbee_helperd_enable=YES && service freesbee_helperd start")
                    : page.working ? page.operation.message : ""
                readonly property bool bad: !SystemHelper.available || (page.working && page.operation.state === "failed")
                visible: text !== ""
                Layout.fillWidth: true
                implicitHeight: noticeText.implicitHeight + Theme.sp3 * 2
                radius: Theme.radiusSm
                color: bad ? Theme.errorSubtle : Theme.surfaceVariant
                border.color: bad ? Theme.error : Theme.border

                Text {
                    id: noticeText
                    anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter; margins: Theme.sp3 }
                    text: notice.text
                    wrapMode: Text.Wrap
                    color: Theme.textPrimary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                }
            }

            // pkg's output while it works, and after.
            Rectangle {
                visible: page.working && page.operation.log.length > 0
                Layout.fillWidth: true
                Layout.preferredHeight: 180
                radius: Theme.radiusSm
                color: Theme.surfaceVariant
                border.color: Theme.border

                ListView {
                    id: log
                    anchors.fill: parent
                    anchors.margins: Theme.sp2
                    clip: true
                    model: page.working ? page.operation.log : []
                    onCountChanged: positionViewAtEnd()
                    QQC.ScrollBar.vertical: QQC.ScrollBar {}
                    delegate: Text {
                        required property var modelData
                        width: ListView.view.width
                        text: modelData
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                        color: Theme.textPrimary
                        font.family: Theme.fontFamilyMono
                        font.pixelSize: Theme.textXs
                    }
                }
            }

            Rectangle { Layout.fillWidth: true; height: 1; color: Theme.border }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: Theme.sp2

                Fact { label: qsTr("Package"); value: page.info.name ?? "" }
                Fact {
                    label: qsTr("Version")
                    value: !page.info.installed ? (page.info.version ?? "")
                         : page.info.installedVersion === page.info.version || !page.info.version ? page.info.installedVersion
                         : qsTr("%1 (%2 in Settings → Updates)").arg(page.info.installedVersion).arg(page.info.version)
                }
                Fact { label: qsTr("Size"); value: page.info.size ?? "" }
                Fact { label: qsTr("Category"); value: page.info.origin ?? "" }
                Fact { label: qsTr("License"); value: page.info.license ?? "" }
                Fact { label: qsTr("Website"); value: page.info.website ?? ""; link: page.info.website ?? "" }
            }

            Text {
                visible: text !== ""
                Layout.fillWidth: true
                Layout.topMargin: Theme.sp2
                text: page.info.description ?? ""
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                lineHeight: 1.2
            }
        }
    }
}
