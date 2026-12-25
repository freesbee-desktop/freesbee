pragma ComponentBehavior: Bound
import QtQuick
import Freesbee.UI
import Freesbee.Settings

// Default Apps: which app opens links, mail, folders and each kind of file,
// and which terminal freesbee uses.
SettingsPage {
    id: page

    title: qsTr("Default Apps")

    Component.onCompleted: DefaultApps.refresh()

    SettingsGroup {
        note: qsTr("Saved in ~/.config/mimeapps.list, which other desktops and xdg-open read too. The terminal opens with Super+Return and runs terminal apps.")

        Repeater {
            model: DefaultApps.categories

            delegate: SettingRow {
                id: row

                required property var modelData

                readonly property var apps: modelData.apps
                readonly property int selectedIndex: apps.findIndex(a => a.id === modelData.current)
                readonly property var selected: selectedIndex >= 0 ? apps[selectedIndex] : null

                label: modelData.label
                description: apps.length === 0 ? qsTr("No installed app can do this")
                           : modelData.custom !== "" ? qsTr("Set to “%1”").arg(modelData.custom)
                           : modelData.automatic ? qsTr("Chosen automatically")
                           : ""

                // Mahina's Dropdown sets its own currentIndex when clicked,
                // which drops a binding: keep it in step both ways.
                onSelectedIndexChanged: if (dropdown.currentIndex !== selectedIndex) dropdown.currentIndex = selectedIndex

                Image {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 20
                    height: 20
                    sourceSize: Qt.size(40, 40)
                    source: row.selected?.iconSource ?? ""
                    visible: source.toString() !== ""
                    fillMode: Image.PreserveAspectFit
                }

                Dropdown {
                    id: dropdown
                    width: 220
                    anchors.verticalCenter: parent.verticalCenter
                    disabled: row.apps.length === 0
                    placeholder: qsTr("Choose an app")
                    model: row.apps.map(a => ({ value: a.id, label: a.name }))
                    currentIndex: row.selectedIndex
                    onCurrentIndexChanged: {
                        if (currentIndex >= 0 && currentIndex !== row.selectedIndex)
                            DefaultApps.setDefault(row.modelData.id, row.apps[currentIndex].id)
                    }
                }
            }
        }
    }
}
