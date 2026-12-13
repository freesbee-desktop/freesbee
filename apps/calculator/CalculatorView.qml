import QtQuick
import QtQuick.Layouts
import Freesbee.UI

// The calculator itself: display and keypad. Main.qml puts it in a window;
// the desktop preview puts it in a mock window.
Item {
    id: root

    implicitWidth: 340
    implicitHeight: layout.implicitHeight

    focus: true

    CalculatorEngine { id: engine }

    // The app's menus, in Mahina MenuBar's format; the top bar shows them.
    readonly property var menus: [
        { label: qsTr("Edit"), items: [
            { label: qsTr("Copy"),  shortcut: "Ctrl+C" },
            { label: qsTr("Paste"), shortcut: "Ctrl+V" },
            { separator: true },
            { label: qsTr("Clear"), shortcut: "Esc", action: function() { engine.clear() } }
        ]},
        { label: qsTr("Help"), items: [
            { label: qsTr("About Calculator") }
        ]}
    ]

    // Keypad: [label, action, argument, kind, accessible name, column span]
    readonly property var keys: [
        ["C", "clear",    "",  "function", qsTr("Clear")],
        ["±", "negate",   "",  "function", qsTr("Change sign")],
        ["%", "percent",  "",  "function", qsTr("Percent")],
        ["÷", "operator", "÷", "operator", qsTr("Divide")],
        ["7", "digit", "7"], ["8", "digit", "8"], ["9", "digit", "9"],
        ["×", "operator", "×", "operator", qsTr("Multiply")],
        ["4", "digit", "4"], ["5", "digit", "5"], ["6", "digit", "6"],
        ["−", "operator", "−", "operator", qsTr("Subtract")],
        ["1", "digit", "1"], ["2", "digit", "2"], ["3", "digit", "3"],
        ["+", "operator", "+", "operator", qsTr("Add")],
        ["0", "digit", "0", "digit", "0", 2],
        [engine.decimalPoint, "point", "", "digit", qsTr("Decimal point")],
        ["=", "equals", "", "equals", qsTr("Equals")]
    ]

    function press(action, argument) {
        if (argument !== "")
            engine[action](argument)
        else
            engine[action]()
    }

    Keys.onPressed: event => {
        const t = event.text
        if (t >= "0" && t <= "9")                          engine.digit(t)
        else if (t === "." || t === ",")                   engine.point()
        else if (t === "+")                                engine.operator("+")
        else if (t === "-")                                engine.operator("−")
        else if (t === "*" || t === "x")                   engine.operator("×")
        else if (t === "/")                                engine.operator("÷")
        else if (t === "%")                                engine.percent()
        else if (t === "=" || event.key === Qt.Key_Return
                 || event.key === Qt.Key_Enter)            engine.equals()
        else if (event.key === Qt.Key_Escape)              engine.clear()
        else if (event.key === Qt.Key_Backspace)           engine.backspace()
        else return
        event.accepted = true
    }

    ColumnLayout {
        id: layout

        anchors.fill: parent
        spacing: 0

        ColumnLayout {
            Layout.fillWidth: true
            Layout.margins: 22
            Layout.bottomMargin: 16
            spacing: 6

            Text {
                Layout.fillWidth: true
                Layout.minimumHeight: 18
                text: engine.expression
                horizontalAlignment: Text.AlignRight
                font.family: Theme.fontFamily
                font.pixelSize: 14
                color: Theme.textSecondary
            }

            Text {
                Layout.fillWidth: true
                Layout.preferredHeight: 50
                text: engine.display
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 20
                font.family: Theme.fontFamily
                font.pixelSize: 46
                font.weight: Font.DemiBold
                font.letterSpacing: -1
                color: Theme.textPrimary

                Accessible.role: Accessible.StaticText
                Accessible.name: text
            }
        }

        GridLayout {
            Layout.fillWidth: true
            Layout.margins: 14
            Layout.topMargin: 0
            columns: 4
            rowSpacing: 8
            columnSpacing: 8

            Repeater {
                model: root.keys

                delegate: Button {
                    id: key

                    required property var modelData
                    readonly property string kind: modelData[3] ?? "digit"

                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    Layout.preferredHeight: 56
                    Layout.columnSpan: modelData[5] ?? 1

                    text: modelData[0]
                    size: Button.Size.Lg
                    radius: Theme.radiusLg
                    focusPolicy: Qt.NoFocus
                    variant: kind === "equals"   ? Button.Variant.Filled
                           : kind === "operator" ? Button.Variant.Tonal
                           : Button.Variant.Neutral

                    Accessible.name: modelData[4] ?? modelData[0]

                    onClicked: root.press(modelData[1], modelData[2])
                }
            }
        }
    }
}
