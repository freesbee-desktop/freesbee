import QtQuick
import Freesbee.UI

// A row with a dropdown kept in step with a setting: `current` is the chosen
// value, `choices` are { value, label }, and picking one emits chosen().
// (Mahina's Dropdown sets its own index when clicked, dropping a binding, so
// the index is set back by hand when `current` changes.)
SettingRow {
    id: row

    property var choices: []
    property string current: ""
    property int dropdownWidth: 200
    signal chosen(string value)

    readonly property int selectedIndex: choices.findIndex(c => c.value === current)
    onSelectedIndexChanged: if (dropdown.currentIndex !== selectedIndex) dropdown.currentIndex = selectedIndex

    Dropdown {
        id: dropdown
        width: row.dropdownWidth
        anchors.verticalCenter: parent.verticalCenter
        model: row.choices
        currentIndex: row.selectedIndex
        onCurrentIndexChanged: if (currentIndex >= 0 && currentIndex !== row.selectedIndex)
                                   row.chosen(row.choices[currentIndex].value)
    }
}
