pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic as QQC
import Freesbee.UI

// What installing or removing would change, before it happens (pkg's dry
// run): the packages, the download, and anything else that goes too. A plan
// the helper refuses (it would remove FreeBSD, pkg or Freesbee) can only be
// closed.
QQC.Popup {
    id: sheet

    property string action: "install"      // or "remove"
    property string title: ""              // the app or package asked for
    property var plan: ({})

    signal confirmed()

    readonly property var packages: plan.packages ?? []
    readonly property var others: packages.filter(p => p.name !== sheet.plan.asked)
    readonly property string refused: plan.refused ?? ""
    readonly property bool missing: (plan.missing ?? []).length > 0

    parent: QQC.Overlay.overlay
    anchors.centerIn: parent
    width: 420
    modal: true
    dim: true
    padding: Theme.sp5
    closePolicy: QQC.Popup.CloseOnEscape

    background: Rectangle {
        color: Theme.surface
        radius: Theme.radiusLg
        border.color: Theme.border
    }
    QQC.Overlay.modal: Rectangle { color: Theme.overlay }

    contentItem: Column {
        spacing: Theme.sp3

        Text {
            width: parent.width
            text: sheet.refused !== "" ? qsTr("%1 can't be removed here").arg(sheet.title)
                : sheet.missing ? qsTr("%1 is not in the repository").arg(sheet.title)
                : sheet.action === "install" ? qsTr("Install %1?").arg(sheet.title)
                : qsTr("Remove %1?").arg(sheet.title)
            wrapMode: Text.Wrap
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textBase
            font.weight: Font.DemiBold
        }
        Text {
            width: parent.width
            wrapMode: Text.Wrap
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
            text: {
                if (sheet.refused !== "")
                    return qsTr("pkg says %1. Removing it from a terminal is still possible, if you know what it takes along.").arg(sheet.refused)
                if (sheet.missing)
                    return qsTr("The package list may be out of date: look for updates in Settings, then try again.")
                if (sheet.packages.length === 0)
                    return qsTr("Nothing to change.")
                if (sheet.action === "install") {
                    const size = sheet.plan.download ? qsTr(" %1 to download.").arg(sheet.plan.download) : ""
                    return sheet.others.length === 0 ? qsTr("One package.") + size
                         : sheet.others.length === 1 ? qsTr("It needs one more package, installed with it.") + size
                         : qsTr("It needs %1 more packages, installed with it.").arg(sheet.others.length) + size
                }
                return sheet.others.length === 0
                    ? qsTr("A boot environment of the system is saved first, so you can go back from Settings → Updates.")
                    : qsTr("These need it and are removed too. A boot environment of the system is saved first, so you can go back from Settings → Updates.")
            }
        }

        // The other packages that go with it.
        Rectangle {
            visible: sheet.refused === "" && sheet.others.length > 0
            width: parent.width
            height: Math.min(list.contentHeight, 160) + Theme.sp2 * 2
            radius: Theme.radiusSm
            color: Theme.surfaceVariant
            border.color: Theme.border

            ListView {
                id: list
                anchors.fill: parent
                anchors.margins: Theme.sp2
                clip: true
                model: sheet.others
                interactive: contentHeight > height
                delegate: Text {
                    required property var modelData
                    width: ListView.view.width
                    text: modelData.name + "  " + (modelData.to || modelData.from)
                    elide: Text.ElideRight
                    color: Theme.textPrimary
                    font.family: Theme.fontFamilyMono
                    font.pixelSize: Theme.textXs
                    lineHeight: 1.3
                }
            }
        }

        Row {
            anchors.right: parent.right
            spacing: Theme.sp2

            Button {
                text: sheet.refused !== "" || sheet.missing || sheet.packages.length === 0 ? qsTr("Close") : qsTr("Cancel")
                variant: Button.Variant.Outlined
                size: Button.Size.Sm
                onClicked: sheet.close()
            }
            Button {
                visible: sheet.refused === "" && !sheet.missing && sheet.packages.length > 0
                text: sheet.action === "install" ? qsTr("Install") : qsTr("Remove")
                variant: sheet.action === "install" ? Button.Variant.Filled : Button.Variant.Danger
                size: Button.Size.Sm
                onClicked: {
                    sheet.close()
                    sheet.confirmed()
                }
            }
        }
    }
}
