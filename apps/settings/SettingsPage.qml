import QtQuick
import QtQuick.Controls.Basic as QQC
import Freesbee.UI

// A section's page: its title, then its groups, scrolling when taller than
// the window. Children go in the column.
QQC.ScrollView {
    id: page

    property string title: ""
    default property alias content: column.data

    contentWidth: availableWidth
    clip: true

    Column {
        id: column

        x: Theme.sp6
        width: page.availableWidth - Theme.sp6 * 2
        topPadding: Theme.sp5
        bottomPadding: Theme.sp6
        spacing: Theme.sp5

        Text {
            text: page.title
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textXl
            font.weight: Font.DemiBold
        }
    }
}
