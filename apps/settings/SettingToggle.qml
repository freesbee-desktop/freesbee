import QtQuick
import Freesbee.UI

// A row with a switch, kept in step with a setting both ways: `checked` is
// bound to the setting, and the switch writes it through `toggled`.
// (Switching a bound Toggle by hand would break the binding, and the row
// would stop following changes made elsewhere, such as quick settings.)
SettingRow {
    id: row

    property bool checked: false
    signal toggled(bool checked)

    Toggle {
        id: toggle
        checked: row.checked
        Accessible.name: row.label
        onToggled: {
            row.toggled(checked)
            checked = Qt.binding(() => row.checked)
        }
    }
}
