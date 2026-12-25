pragma ComponentBehavior: Bound
import QtQuick
import Freesbee.UI
import Freesbee.Settings

// Keyboard: layouts (the first is the one in use at login; a shortcut
// switches between them), Caps Lock, and key repeat. Saved in settings.ini;
// freesbee writes labwc's configuration from it and labwc applies it at once.
SettingsPage {
    id: page

    title: qsTr("Keyboard")

    function text(key) {
        return FreesbeeSettings.value(key, "").trim()
    }

    // The layouts as [{ layout, variant }], in order. None set: XKB's default
    // (US English).
    readonly property var layouts: {
        void FreesbeeSettings.revision
        const ls = text("keyboard/layouts").split(",").map(s => s.trim())
        const vs = text("keyboard/variants").split(",").map(s => s.trim())
        return ls.filter(l => l !== "").map((l, i) => ({ layout: l, variant: vs[i] ?? "" }))
    }
    readonly property bool usingDefault: layouts.length === 0
    readonly property var shown: usingDefault ? [{ layout: "us", variant: "" }] : layouts

    function saveLayouts(list) {
        FreesbeeSettings.setValue("keyboard/layouts", list.map(l => l.layout).join(","), "")
        const variants = list.map(l => l.variant)
        FreesbeeSettings.setValue("keyboard/variants",
                                  variants.some(v => v !== "") ? variants.join(",") : "", "")
        // A switching shortcut once there is more than one layout.
        if (list.length > 1 && option("grp:") === "")
            setOption("grp:", "grp:win_space_toggle")
    }

    function addLayout(layout, variant) {
        const list = shown.slice()
        if (!list.some(l => l.layout === layout && l.variant === variant))
            list.push({ layout: layout, variant: variant })
        saveLayouts(list)
    }

    function removeLayout(index) {
        const list = shown.slice()
        list.splice(index, 1)
        saveLayouts(list)
    }

    function moveUp(index) {
        const list = shown.slice()
        const item = list.splice(index, 1)[0]
        list.splice(index - 1, 0, item)
        saveLayouts(list)
    }

    // XKB options: one "grp:" (switching shortcut) and one "caps:" (Caps
    // Lock) entry are managed here; others in the file are kept.
    readonly property var options: {
        void FreesbeeSettings.revision
        return text("keyboard/options").split(",").map(s => s.trim()).filter(s => s !== "")
    }
    function option(prefix) {
        return options.find(o => o.startsWith(prefix)) ?? ""
    }
    function setOption(prefix, value) {
        const list = options.filter(o => !o.startsWith(prefix))
        if (value !== "")
            list.push(value)
        FreesbeeSettings.setValue("keyboard/options", list.join(","), "")
    }

    readonly property var switchChoices: [
        { value: "grp:win_space_toggle", label: qsTr("Super+Space") },
        { value: "grp:alt_shift_toggle", label: qsTr("Alt+Shift") },
        { value: "grp:ctrl_shift_toggle", label: qsTr("Ctrl+Shift") },
        { value: "grp:caps_toggle", label: qsTr("Caps Lock") }
    ]
    readonly property var capsChoices: [
        { value: "", label: qsTr("Caps Lock") },
        { value: "caps:ctrl_modifier", label: qsTr("Control") },
        { value: "caps:escape", label: qsTr("Escape") },
        { value: "caps:none", label: qsTr("Nothing") }
    ]

    // A Dropdown kept in step with a setting (it sets its own index when
    // clicked, dropping a binding).
    component ChoiceRow: SettingRow {
        id: row

        property var choices: []
        property string current: ""
        signal chosen(string value)

        readonly property int selectedIndex: choices.findIndex(c => c.value === current)
        onSelectedIndexChanged: if (dropdown.currentIndex !== selectedIndex) dropdown.currentIndex = selectedIndex

        Dropdown {
            id: dropdown
            width: 200
            anchors.verticalCenter: parent.verticalCenter
            model: row.choices
            currentIndex: row.selectedIndex
            onCurrentIndexChanged: if (currentIndex >= 0 && currentIndex !== row.selectedIndex)
                                       row.chosen(row.choices[currentIndex].value)
        }
    }

    // A slider saved when it stops moving, so a drag writes the file once.
    component SliderRow: SettingRow {
        id: row

        property string key: ""
        property real fallback: 0
        property alias from: slider.from
        property alias to: slider.to
        property alias stepSize: slider.stepSize
        property string lowLabel: ""
        property string highLabel: ""

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: row.lowLabel
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textXs
        }
        Slider {
            id: slider
            width: 180
            anchors.verticalCenter: parent.verticalCenter
            value: { void FreesbeeSettings.revision; return FreesbeeSettings.value(row.key, row.fallback) }
            onMoved: save.restart()
            Accessible.name: row.label
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: row.highLabel
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textXs
        }
        Timer {
            id: save
            interval: 250
            onTriggered: FreesbeeSettings.setValue(row.key, slider.value, row.fallback)
        }
    }

    SettingsGroup {
        heading: qsTr("Input sources")
        note: page.shown.length > 1
              ? qsTr("The first layout is used when you log in; the shortcut switches between them.")
              : qsTr("Add another layout to switch between them with a shortcut.")

        Repeater {
            model: page.shown
            delegate: SettingRow {
                id: layoutRow

                required property var modelData
                required property int index

                label: KeyboardLayouts.name(modelData.layout, modelData.variant)
                description: page.usingDefault ? qsTr("System default") : ""

                Button {
                    visible: layoutRow.index > 0
                    iconOnly: true
                    iconName: Icons.arrowUp
                    variant: Button.Variant.Ghost
                    size: Button.Size.Sm
                    Accessible.name: qsTr("Move up")
                    onClicked: page.moveUp(layoutRow.index)
                }
                Button {
                    visible: page.shown.length > 1
                    iconOnly: true
                    iconName: Icons.minus
                    variant: Button.Variant.Ghost
                    size: Button.Size.Sm
                    Accessible.name: qsTr("Remove")
                    onClicked: page.removeLayout(layoutRow.index)
                }
            }
        }

        SettingRow {
            label: qsTr("Add a layout")

            ComboBox {
                id: add
                width: 260
                anchors.verticalCenter: parent.verticalCenter
                placeholder: qsTr("Search layouts…")
                model: KeyboardLayouts.all.map(l => ({ value: l.id, label: l.name }))
                onSelectionChanged: (index, item) => {
                    const l = KeyboardLayouts.all[index]
                    page.addLayout(l.layout, l.variant)
                    currentIndex = -1
                }
            }
        }

        ChoiceRow {
            visible: page.shown.length > 1
            label: qsTr("Switch layouts with")
            choices: page.switchChoices
            current: page.option("grp:")
            onChosen: value => page.setOption("grp:", value)
        }
    }

    SettingsGroup {
        heading: qsTr("Keys")

        ChoiceRow {
            label: qsTr("Caps Lock key")
            choices: page.capsChoices
            current: page.option("caps:")
            onChosen: value => page.setOption("caps:", value)
        }

        SliderRow {
            label: qsTr("Delay until repeat")
            key: "keyboard/repeatDelay"
            fallback: 600
            from: 1000
            to: 150
            stepSize: 50
            lowLabel: qsTr("Long")
            highLabel: qsTr("Short")
        }

        SliderRow {
            label: qsTr("Key repeat rate")
            key: "keyboard/repeatRate"
            fallback: 25
            from: 5
            to: 60
            stepSize: 1
            lowLabel: qsTr("Slow")
            highLabel: qsTr("Fast")
        }

        SettingRow {
            label: qsTr("Try it")

            Input {
                width: 260
                anchors.verticalCenter: parent.verticalCenter
                placeholderText: qsTr("Type here to test")
            }
        }
    }
}
