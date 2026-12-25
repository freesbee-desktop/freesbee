pragma ComponentBehavior: Bound
import QtQuick
import Freesbee.UI
import Freesbee.Settings

// Displays: arrangement, resolution, refresh rate, scale and rotation of each
// screen, over wlr-output-management. A change applies at once; changes that
// could leave a screen unusable (resolution, refresh, scale, rotation,
// turning a screen off) ask to be kept and go back by themselves after 15 s,
// as on macOS. Kept setups are saved per set of connected screens, and the
// shell applies them at login and when screens are plugged in.
SettingsPage {
    id: page

    title: qsTr("Displays")

    readonly property var outputs: Displays.outputs
    property string selectedName: ""
    readonly property var selected: outputs.find(o => o.name === selectedName) ?? outputs[0] ?? null

    // The setup before the last change waiting to be kept, or null.
    property var previous: null
    property int countdown: 0
    property string error: ""

    function logical(o) {
        const rotated = o.transform % 2 === 1
        const w = Math.round((rotated ? o.height : o.width) / o.scale)
        const h = Math.round((rotated ? o.width : o.height) / o.scale)
        return { w: w, h: h }
    }

    // Applies a change to the selected output. confirm: ask to keep it.
    function change(fields, confirm) {
        const setup = Displays.currentSetup()
        const item = setup.find(s => s.name === page.selected.name)
        const before = page.logical(item)
        for (const k in fields)
            item[k] = fields[k]
        // A screen that grew or shrank pushes or pulls the screens to its
        // right and below it, so they keep touching.
        if (item.enabled) {
            const after = page.logical(item)
            for (const s of setup) {
                if (s === item || !s.enabled)
                    continue
                if (s.x >= item.x + before.w)
                    s.x += after.w - before.w
                if (s.y >= item.y + before.h)
                    s.y += after.h - before.h
            }
        }
        if (confirm && page.previous === null)
            page.previous = Displays.currentSetup()
        page.pendingConfirm = confirm
        page.error = ""
        Displays.apply(setup, false)
    }

    property bool pendingConfirm: false

    function keep() {
        keepTimer.stop()
        page.previous = null
        Displays.save()
    }

    function revert() {
        keepTimer.stop()
        const setup = page.previous
        page.previous = null
        page.pendingConfirm = false
        if (setup)
            Displays.apply(setup, false)
    }

    Connections {
        target: Displays
        function onFinished(ok, test) {
            if (test)
                return
            if (!ok) {
                page.error = qsTr("The display could not use that setting.")
                if (page.previous) {
                    keepTimer.stop()
                    page.previous = null
                }
                return
            }
            if (page.pendingConfirm && page.previous) {
                page.countdown = 15
                keepTimer.restart()
            } else if (!page.previous) {
                Displays.save()
            }
            page.pendingConfirm = false
        }
    }

    Timer {
        id: keepTimer
        interval: 1000
        repeat: true
        onTriggered: {
            page.countdown -= 1
            if (page.countdown <= 0)
                page.revert()
        }
    }

    // ------------------------------------------------------------- No screens
    SettingsGroup {
        visible: !Displays.available
        SettingRow {
            label: qsTr("Display settings are not available")
            description: qsTr("They need the freesbee session (labwc), which lets apps change the screens.")
        }
    }

    // ---------------------------------------------------------- Keep changes?
    Rectangle {
        visible: page.previous !== null && keepTimer.running
        width: parent.width
        height: keepRow.implicitHeight + Theme.sp3 * 2
        radius: Theme.radiusMd
        color: Theme.warningSubtle
        border.color: Theme.warning

        Row {
            id: keepRow
            anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter; margins: Theme.sp4 }
            spacing: Theme.sp3

            Text {
                width: parent.width - keepButton.width - revertButton.width - Theme.sp3 * 2
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Keep these display settings? Going back in %n s.", "", page.countdown)
                wrapMode: Text.Wrap
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
            }
            Button {
                id: revertButton
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Go Back")
                variant: Button.Variant.Outlined
                size: Button.Size.Sm
                onClicked: page.revert()
            }
            Button {
                id: keepButton
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Keep")
                size: Button.Size.Sm
                onClicked: page.keep()
            }
        }
    }

    Text {
        visible: page.error !== ""
        text: page.error
        color: Theme.error
        font.family: Theme.fontFamily
        font.pixelSize: Theme.textSm
    }

    // ------------------------------------------------------------ Arrangement
    SettingsGroup {
        visible: Displays.available && page.outputs.length > 1
        heading: qsTr("Arrangement")
        note: qsTr("Drag the screens to match where they are on your desk. Click one to change it below.")

        Item {
            id: arrangement

            width: parent.width
            height: 220

            readonly property var enabledOutputs: page.outputs.filter(o => o.enabled)
            // The bounding box of the enabled screens, fitted in the area.
            readonly property var box: {
                let x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9
                for (const o of enabledOutputs) {
                    const l = page.logical(o)
                    x0 = Math.min(x0, o.x); y0 = Math.min(y0, o.y)
                    x1 = Math.max(x1, o.x + l.w); y1 = Math.max(y1, o.y + l.h)
                }
                if (enabledOutputs.length === 0)
                    return { x: 0, y: 0, w: 1, h: 1 }
                return { x: x0, y: y0, w: x1 - x0, h: y1 - y0 }
            }
            readonly property real factor: Math.min((width - 40) / (box.w * 1.6), (height - 40) / (box.h * 1.3))
            readonly property real originX: (width - box.w * factor) / 2
            readonly property real originY: (height - box.h * factor) / 2

            // Snaps a dropped screen to the nearest edge of another one, so
            // screens touch (no gaps, no overlap), and returns its position.
            function snap(name, x, y, w, h) {
                let best = null
                for (const o of enabledOutputs) {
                    if (o.name === name)
                        continue
                    const l = page.logical(o)
                    const candidates = [
                        { x: o.x + l.w, y: y },        // right of it
                        { x: o.x - w, y: y },          // left of it
                        { x: x, y: o.y + l.h },        // below it
                        { x: x, y: o.y - h }           // above it
                    ]
                    for (const c of candidates) {
                        // Keep the screens overlapping along the shared edge.
                        if (c.x === o.x + l.w || c.x === o.x - w)
                            c.y = Math.max(o.y - h + 1, Math.min(c.y, o.y + l.h - 1))
                        else
                            c.x = Math.max(o.x - w + 1, Math.min(c.x, o.x + l.w - 1))
                        const dist = Math.hypot(c.x - x, c.y - y)
                        if (!best || dist < best.dist)
                            best = { x: c.x, y: c.y, dist: dist }
                    }
                }
                return best ? { x: Math.round(best.x), y: Math.round(best.y) } : { x: x, y: y }
            }

            Repeater {
                model: arrangement.enabledOutputs
                delegate: Rectangle {
                    id: screen

                    required property var modelData
                    readonly property var size: page.logical(modelData)
                    readonly property bool isSelected: page.selected && page.selected.name === modelData.name

                    x: arrangement.originX + (modelData.x - arrangement.box.x) * arrangement.factor
                    y: arrangement.originY + (modelData.y - arrangement.box.y) * arrangement.factor
                    width: size.w * arrangement.factor
                    height: size.h * arrangement.factor
                    radius: Theme.radiusSm
                    color: isSelected ? Theme.primary : Theme.surfaceVariant
                    border.color: isSelected ? Theme.primary : Theme.borderStrong
                    border.width: 2
                    z: drag.active ? 3 : isSelected ? 2 : 1

                    Accessible.role: Accessible.Button
                    Accessible.name: modelData.title

                    Text {
                        anchors.centerIn: parent
                        width: parent.width - 8
                        horizontalAlignment: Text.AlignHCenter
                        text: screen.modelData.title
                        elide: Text.ElideRight
                        color: screen.isSelected ? Theme.textOnPrimary : Theme.textPrimary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textXs
                    }

                    DragHandler {
                        id: drag
                        enabled: arrangement.enabledOutputs.length > 1
                        onActiveChanged: {
                            page.selectedName = screen.modelData.name
                            if (active)
                                return
                            const f = arrangement.factor
                            const wantX = (screen.x - arrangement.originX) / f + arrangement.box.x
                            const wantY = (screen.y - arrangement.originY) / f + arrangement.box.y
                            const pos = arrangement.snap(screen.modelData.name, wantX, wantY, screen.size.w, screen.size.h)
                            // Move everyone so the top-left screen sits at 0,0.
                            const setup = Displays.currentSetup()
                            const moved = setup.find(s => s.name === screen.modelData.name)
                            moved.x = pos.x
                            moved.y = pos.y
                            const on = setup.filter(s => s.enabled)
                            const minX = Math.min(...on.map(s => s.x)), minY = Math.min(...on.map(s => s.y))
                            for (const s of on) { s.x -= minX; s.y -= minY }
                            page.pendingConfirm = false
                            Displays.apply(setup, false)
                        }
                    }
                    TapHandler { onTapped: page.selectedName = screen.modelData.name }
                    HoverHandler { cursorShape: Qt.OpenHandCursor }
                }
            }
        }
    }

    // --------------------------------------------------- The selected screen
    SettingsGroup {
        visible: Displays.available && page.selected !== null
        heading: page.selected ? page.selected.title : ""
        note: page.selected && page.selected.physicalWidth > 0
              ? qsTr("%1 · %2 × %3 mm").arg(page.selected.name).arg(page.selected.physicalWidth).arg(page.selected.physicalHeight)
              : (page.selected ? page.selected.name : "")

        SettingToggle {
            visible: page.outputs.length > 1
            label: qsTr("Use this display")
            // The last screen on cannot be turned off.
            enabled: !(page.selected?.enabled && page.outputs.filter(o => o.enabled).length === 1)
            checked: page.selected?.enabled ?? false
            onToggled: checked => page.change({ enabled: checked }, !checked)
        }

        ChoiceRow {
            visible: page.selected?.enabled ?? false
            label: qsTr("Resolution")
            dropdownWidth: 240
            choices: {
                const o = page.selected
                if (!o)
                    return []
                const seen = {}
                const list = []
                o.modes.forEach((m, i) => {
                    const key = m.width + "x" + m.height
                    if (seen[key])
                        return
                    seen[key] = true
                    const recommended = o.preferredMode >= 0 && o.modes[o.preferredMode].width === m.width
                                        && o.modes[o.preferredMode].height === m.height
                    list.push({ value: key, label: recommended ? qsTr("%1 × %2 (recommended)").arg(m.width).arg(m.height)
                                                               : qsTr("%1 × %2").arg(m.width).arg(m.height) })
                })
                return list
            }
            current: page.selected ? page.selected.width + "x" + page.selected.height : ""
            onChosen: value => {
                const [w, h] = value.split("x").map(Number)
                // The fastest refresh of that size.
                const best = page.selected.modes.filter(m => m.width === w && m.height === h)
                                                 .sort((a, b) => b.refresh - a.refresh)[0]
                page.change({ width: w, height: h, refresh: best ? best.refresh : 0 }, true)
            }
        }

        ChoiceRow {
            visible: (page.selected?.enabled ?? false) && choices.length > 1
            label: qsTr("Refresh rate")
            choices: {
                const o = page.selected
                if (!o)
                    return []
                const list = []
                for (const m of o.modes) {
                    if (m.width !== o.width || m.height !== o.height)
                        continue
                    const value = m.refresh.toFixed(2)
                    if (!list.some(c => c.value === value))
                        list.push({ value: value, label: qsTr("%1 Hz").arg(Math.round(m.refresh * 100) / 100) })
                }
                return list
            }
            current: page.selected ? page.selected.refresh.toFixed(2) : ""
            onChosen: value => page.change({ refresh: Number(value) }, true)
        }

        ChoiceRow {
            visible: page.selected?.enabled ?? false
            label: qsTr("Scale")
            description: qsTr("Makes text and everything else bigger or smaller")
            readonly property var steps: [1, 1.25, 1.5, 1.75, 2, 2.5, 3]
            choices: {
                const list = steps.map(s => ({ value: s.toFixed(2), label: Math.round(s * 100) + " %" }))
                const cur = page.selected ? page.selected.scale.toFixed(2) : ""
                if (cur !== "" && !list.some(c => c.value === cur))
                    list.push({ value: cur, label: Math.round(page.selected.scale * 100) + " %" })
                return list
            }
            current: page.selected ? page.selected.scale.toFixed(2) : ""
            onChosen: value => page.change({ scale: Number(value) }, true)
        }

        ChoiceRow {
            visible: page.selected?.enabled ?? false
            label: qsTr("Rotation")
            choices: [
                { value: "0", label: qsTr("Standard") },
                { value: "1", label: qsTr("90°") },
                { value: "2", label: qsTr("180°") },
                { value: "3", label: qsTr("270°") }
            ]
            current: page.selected ? String(page.selected.transform) : "0"
            onChosen: value => page.change({ transform: Number(value) }, true)
        }
    }
}
