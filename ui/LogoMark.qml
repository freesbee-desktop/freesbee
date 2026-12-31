import QtQuick

// The bee's body as a honey circle, the mascot's small form (Settings → About;
// the top bar has HiveMark).
// With `striped` it carries the body's two navy stripes, so it reads as the
// bee and not as a status light; without, it is a plain circle.
Canvas {
    id: mark

    property real size: 14
    property bool striped: true

    width: size
    height: size
    antialiasing: true

    onSizeChanged: requestPaint()
    onStripedChanged: requestPaint()

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        const r = width / 2
        ctx.beginPath()
        ctx.arc(r, r, r, 0, Math.PI * 2)
        ctx.fillStyle = "#F5B700"
        ctx.fill()
        if (!striped)
            return
        ctx.save()
        ctx.clip()
        ctx.fillStyle = "#14283D"
        const band = Math.max(1.5, height * 0.16)
        ctx.fillRect(0, height * 0.42, width, band)
        ctx.fillRect(0, height * 0.70, width, band)
        ctx.restore()
    }
}
