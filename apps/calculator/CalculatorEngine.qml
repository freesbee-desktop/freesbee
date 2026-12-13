import QtQuick

// Calculator state and arithmetic, kept apart from the buttons so it can be tested alone.
// Numbers are kept with "." internally and shown with the locale's decimal point.
QtObject {
    id: engine

    readonly property string decimalPoint: Qt.locale().decimalPoint
    readonly property int maxDigits: 12

    property string entry: "0"      // what is being typed, or the last result
    property string expression: ""  // the line above the display, e.g. "128 × 3 ="
    property var accumulator: null
    property string pendingOperator: ""
    property bool fresh: true       // the next digit starts a new number
    property bool error: false

    readonly property string display: error ? qsTr("Error") : entry.replace(".", decimalPoint)

    function format(n) {
        if (!isFinite(n))
            return null
        return String(parseFloat(n.toPrecision(maxDigits)))
    }

    function shown(text) {
        return text.replace(".", decimalPoint)
    }

    function apply(a, op, b) {
        switch (op) {
        case "+": return a + b
        case "−": return a - b
        case "×": return a * b
        case "÷": return b === 0 ? NaN : a / b
        }
        return b
    }

    function setResult(n) {
        const text = format(n)
        error = text === null
        entry = error ? "0" : text
    }

    function digit(d) {
        if (fresh || error || entry === "0") {
            entry = d
            fresh = false
            error = false
            return
        }
        if (entry.replace(/[-.]/g, "").length >= maxDigits)
            return
        entry += d
    }

    function point() {
        if (fresh || error) {
            entry = "0."
            fresh = false
            error = false
        } else if (entry.indexOf(".") < 0) {
            entry += "."
        }
    }

    function operator(op) {
        if (error)
            return
        let value = parseFloat(entry)
        if (pendingOperator !== "" && !fresh && accumulator !== null)
            value = apply(accumulator, pendingOperator, value)
        setResult(value)
        if (error) {
            clear()
            error = true
            return
        }
        accumulator = parseFloat(entry)
        pendingOperator = op
        fresh = true
        expression = shown(entry) + " " + op
    }

    function equals() {
        if (pendingOperator === "" || accumulator === null || error)
            return
        const b = parseFloat(entry)
        expression = shown(format(accumulator)) + " " + pendingOperator + " " + shown(entry) + " ="
        setResult(apply(accumulator, pendingOperator, b))
        accumulator = null
        pendingOperator = ""
        fresh = true
    }

    function clear() {
        entry = "0"
        expression = ""
        accumulator = null
        pendingOperator = ""
        fresh = true
        error = false
    }

    function negate() {
        if (!error && entry !== "0")
            entry = entry.startsWith("-") ? entry.slice(1) : "-" + entry
    }

    function percent() {
        if (!error) {
            setResult(parseFloat(entry) / 100)
            fresh = false
        }
    }

    function backspace() {
        if (fresh || error)
            return
        entry = entry.length > 1 && entry !== "-0" ? entry.slice(0, -1) : "0"
        if (entry === "-")
            entry = "0"
    }
}
