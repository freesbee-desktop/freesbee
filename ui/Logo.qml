import QtQuick

// The Freesbee logo: the Builder, a round bee with sunglasses and a
// tail-shaped stinger. Set `dark` when it sits on a dark background: the
// outlines, antennae and tail turn off-white. Below 32 px it drops the smile
// and thickens its lines, so the glasses and stripes still read.
Canvas {
    id: logo

    property real size: 24
    property bool dark: false

    readonly property color honey: "#F5B700"
    readonly property color navy: "#14283D"
    readonly property color ink: dark ? "#F5F5F2" : navy
    readonly property color wing: "#DCEBF7"
    readonly property bool small: size < 32

    width: size
    height: size
    antialiasing: true

    onDarkChanged: requestPaint()
    onSizeChanged: requestPaint()

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()

        // The artwork is drawn on a 200-unit grid; this box holds all of it,
        // tail included, centered.
        const box = 150
        ctx.scale(width / box, height / box)
        ctx.translate(box / 2 - 93, box / 2 - 110.5)

        const w = small ? 1.5 : 1
        ctx.lineCap = "round"
        ctx.lineJoin = "round"

        function strokePath(build, color, lineWidth) {
            ctx.beginPath(); build(); ctx.strokeStyle = color; ctx.lineWidth = lineWidth; ctx.stroke()
        }
        function wingAt(cx, cy, angle) {
            ctx.save()
            ctx.translate(cx, cy); ctx.rotate(angle * Math.PI / 180)
            ctx.beginPath(); ctx.ellipse(-22, -30, 44, 60)
            ctx.fillStyle = wing; ctx.fill()
            ctx.strokeStyle = ink; ctx.lineWidth = 3.5 * w; ctx.stroke()
            ctx.restore()
        }
        function body() { ctx.beginPath(); ctx.ellipse(44, 72, 104, 96) }

        // Antennae
        strokePath(() => { ctx.moveTo(84, 76); ctx.quadraticCurveTo(78, 54, 66, 46) }, ink, 4 * w)
        strokePath(() => { ctx.moveTo(108, 76); ctx.quadraticCurveTo(114, 54, 126, 46) }, ink, 4 * w)
        ctx.fillStyle = ink
        ctx.beginPath(); ctx.arc(66, 46, 6 * w, 0, Math.PI * 2); ctx.fill()
        ctx.beginPath(); ctx.arc(126, 46, 6 * w, 0, Math.PI * 2); ctx.fill()

        wingAt(58, 84, -30)
        wingAt(134, 84, 30)

        // Tail, ending in a heart-shaped tip
        strokePath(() => { ctx.moveTo(64, 148); ctx.quadraticCurveTo(40, 152, 38, 168) }, ink, 6 * w)
        ctx.save()
        ctx.translate(38, 169); ctx.scale(small ? 0.67 : 0.56, small ? 0.67 : 0.56)
        ctx.beginPath()
        ctx.moveTo(0, 20)
        ctx.bezierCurveTo(-22, 6, -20, -12, -8, -10)
        ctx.bezierCurveTo(-2, -9, 0, -4, 0, 0)
        ctx.bezierCurveTo(0, -4, 2, -9, 8, -10)
        ctx.bezierCurveTo(20, -12, 22, 6, 0, 20)
        ctx.closePath()
        ctx.fillStyle = ink; ctx.fill()
        ctx.restore()

        // Body with two stripes
        body(); ctx.fillStyle = honey; ctx.fill()
        ctx.save()
        body(); ctx.clip()
        ctx.fillStyle = navy
        ctx.fillRect(40, 134, 120, 12)
        ctx.fillRect(40, 156, 120, 12)
        ctx.restore()
        body(); ctx.strokeStyle = ink; ctx.lineWidth = 4 * w; ctx.stroke()

        // Sunglasses
        ctx.save()
        ctx.translate(96, 113); ctx.scale(0.565, 0.565)
        ctx.lineWidth = 6
        strokePath(() => { ctx.moveTo(-62, -30); ctx.lineTo(62, -30) }, navy, 6)
        function lens(x0, x1) {
            const mid = (x0 + x1) / 2
            ctx.beginPath()
            ctx.moveTo(x0, -30); ctx.lineTo(x1, -30)
            ctx.quadraticCurveTo(x1, 8, mid, 8)
            ctx.quadraticCurveTo(x0, 8, x0, -30)
            ctx.closePath()
            ctx.fillStyle = navy; ctx.fill()
            ctx.strokeStyle = navy; ctx.stroke()
        }
        lens(-64, -4)
        lens(4, 64)
        if (!small) {
            strokePath(() => { ctx.moveTo(-50, -20); ctx.lineTo(-38, -20) }, "#FFFFFF", 5)
            strokePath(() => { ctx.moveTo(18, -20); ctx.lineTo(30, -20) }, "#FFFFFF", 5)
        }
        ctx.restore()

        // Smile
        if (!small)
            strokePath(() => { ctx.moveTo(87, 123); ctx.quadraticCurveTo(96, 131, 105, 123) }, navy, 3.5)
    }
}
