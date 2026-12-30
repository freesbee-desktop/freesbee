pragma ComponentBehavior: Bound
import QtQuick

// Procedural honeycomb backdrop for Freesbee's lock and login screens.
// Draws the radial gradient and faint honeycomb grid once on a static Canvas,
// then gently breathes a handful of individual honey-lit cells independently
// when `animated` is true.
Item {
    id: root

    property bool dark: true
    property bool animated: true
    property string pattern: "wave" // "wave" | "corners"
    property bool sample: false
    // Lit cells, still or breathing, stay out of a column this wide in the
    // center, where the lock screen's clock and password field sit (0: none).
    property real clearWidth: 0

    property var _candidateCells: []
    property var _occupied: ({})

    readonly property real _hexRadius: Math.max(18, height * 0.045)
    readonly property bool _livePulse: animated && !sample && visible

    function _pickFreeCell(previousId: int): var {
        if (previousId >= 0) {
            const cleaned = Object.assign({}, _occupied)
            delete cleaned[previousId]
            _occupied = cleaned
        }
        if (_candidateCells.length === 0)
            return null

        for (let attempt = 0; attempt < 24; ++attempt) {
            const idx = Math.floor(Math.random() * _candidateCells.length)
            if (!_occupied[idx]) {
                const next = Object.assign({}, _occupied)
                next[idx] = true
                _occupied = next
                const cell = _candidateCells[idx]
                return { id: idx, cx: cell.cx, cy: cell.cy, fade: cell.fade }
            }
        }
        return null
    }

    function _rebuild(): void {
        _occupied = ({})
        baseCanvas.requestPaint()
    }

    onDarkChanged: _rebuild()
    onPatternChanged: _rebuild()
    onAnimatedChanged: _rebuild()
    onSampleChanged: _rebuild()
    onClearWidthChanged: _rebuild()
    onWidthChanged: _rebuild()
    onHeightChanged: _rebuild()

    // ── Static base layer: radial gradient + faint honeycomb (0% idle CPU) ───
    Canvas {
        id: baseCanvas
        anchors.fill: parent
        renderStrategy: Canvas.Immediate

        onPaint: {
            const ctx = getContext("2d")
            const w = width
            const h = height
            if (w <= 0 || h <= 0)
                return

            const isDark = root.dark
            const isWave = root.pattern !== "corners"
            const drawStaticLit = !root._livePulse

            const g = ctx.createRadialGradient(w * 0.5, h * 0.48, 0,
                                               w * 0.5, h * 0.48, Math.hypot(w, h) * 0.62)
            if (isDark) {
                g.addColorStop(0, "#1B3654")
                g.addColorStop(0.55, "#14283D")
                g.addColorStop(1, "#0B1724")
            } else {
                g.addColorStop(0, "#FBFBF8")
                g.addColorStop(0.6, "#F5F5F2")
                g.addColorStop(1, "#E7E8E3")
            }
            ctx.fillStyle = g
            ctx.fillRect(0, 0, w, h)

            const r = root._hexRadius
            const dx = Math.sqrt(3) * r
            const dy = 1.5 * r
            const corners = [[w, h, 0.54], [0, 0, 0.40]]

            function smooth(t) {
                t = Math.max(0, Math.min(1, t))
                return t * t * (3 - 2 * t)
            }
            function wavePath(x) {
                const t = x / w
                return h * (0.84 - 0.58 * t) + h * 0.09 * Math.sin(t * Math.PI * 2.2)
            }
            function cellFade(x, y) {
                if (isWave)
                    return smooth(1 - Math.abs(y - wavePath(x)) / (h * 0.34))
                let f = 0
                for (const c of corners)
                    f = Math.max(f, smooth(1 - Math.hypot(x - c[0], y - c[1]) / (Math.hypot(w, h) * c[2])))
                return f
            }
            function hash(i, j) {
                const s = Math.sin(i * 127.1 + j * 311.7) * 43758.5453
                return s - Math.floor(s)
            }
            // A cell is clear when no part of it reaches into the center column.
            function inClearColumn(cx) {
                return root.clearWidth > 0 && Math.abs(cx - w / 2) < root.clearWidth / 2 + r
            }
            function traceHex(cx, cy, rad) {
                ctx.beginPath()
                for (let k = 0; k < 6; ++k) {
                    const a = Math.PI / 180 * (60 * k - 30)
                    const px = cx + rad * Math.cos(a)
                    const py = cy + rad * Math.sin(a)
                    if (k === 0) ctx.moveTo(px, py)
                    else ctx.lineTo(px, py)
                }
                ctx.closePath()
            }

            const cells = []
            ctx.lineWidth = Math.max(1, h / 900)

            for (let j = -1; j * dy < h + r; ++j) {
                for (let i = -1; i * dx < w + dx; ++i) {
                    const cx = i * dx + (j % 2 ? dx / 2 : 0)
                    const cy = j * dy
                    const f = cellFade(cx, cy)
                    if (f <= 0.015)
                        continue

                    traceHex(cx, cy, r * 0.94)
                    const staticLit = drawStaticLit && !inClearColumn(cx) && (
                        isWave
                        ? (hash(i, j) < 0.16 * f * f && f > 0.45 && hash(i - 1, j) >= 0.16)
                        : (hash(i, j) < 0.07 && f > 0.25)
                    )

                    if (staticLit) {
                        const glow = 0.55 + 0.45 * hash(j, i)
                        ctx.fillStyle = isDark
                            ? `rgba(245,183,0,${0.10 * f * glow})`
                            : `rgba(245,183,0,${0.18 * f * glow})`
                        ctx.fill()
                        ctx.strokeStyle = isDark
                            ? `rgba(245,183,0,${0.65 * f * glow})`
                            : `rgba(217,150,0,${0.60 * f * glow})`
                    } else {
                        if (isWave) {
                            ctx.fillStyle = isDark
                                ? `rgba(245,245,242,${0.022 * f})`
                                : `rgba(20,40,61,${0.022 * f})`
                            ctx.fill()
                        }
                        ctx.strokeStyle = isDark
                            ? `rgba(245,245,242,${0.065 * f})`
                            : `rgba(20,40,61,${0.075 * f})`
                    }
                    ctx.stroke()

                    if (f > 0.28 && cx > r && cx < w - r && cy > r && cy < h - r && !inClearColumn(cx))
                        cells.push({ cx: cx, cy: cy, fade: f })
                }
            }

            root._candidateCells = cells
        }
    }

    // ── Breathing golden cells (active only when animated and visible) ───────
    Repeater {
        model: root._livePulse ? 7 : 0

        delegate: Item {
            id: pulseCell
            required property int index

            property int cellId: -1
            property real targetOpacity: 0.72
            property int initialDelayMs: 250 + index * 650 + Math.floor(Math.random() * 400)
            property int fadeInMs: 1800 + (index % 3) * 450
            property int holdMs: 650 + (index % 4) * 300
            property int fadeOutMs: 2200 + (index % 3) * 500
            property int restMs: 900 + Math.floor(Math.random() * 2400)

            width: Math.ceil(root._hexRadius * 2.4)
            height: Math.ceil(root._hexRadius * 2.4)
            opacity: 0

            function relocate(): void {
                const picked = root._pickFreeCell(cellId)
                if (!picked) {
                    cellId = -1
                    targetOpacity = 0
                    return
                }
                cellId = picked.id
                x = picked.cx - width * 0.5
                y = picked.cy - height * 0.5
                targetOpacity = (0.45 + Math.random() * 0.45) * Math.min(1.0, picked.fade + 0.15)
                fadeInMs = 1600 + Math.floor(Math.random() * 1400)
                holdMs = 500 + Math.floor(Math.random() * 1200)
                fadeOutMs = 2000 + Math.floor(Math.random() * 1600)
                restMs = 700 + Math.floor(Math.random() * 2600)
            }

            Canvas {
                id: hexGlow
                anchors.fill: parent
                renderStrategy: Canvas.Immediate

                readonly property bool isDark: root.dark
                readonly property real rad: root._hexRadius * 0.94
                onIsDarkChanged: requestPaint()
                onRadChanged: requestPaint()

                onPaint: {
                    const ctx = getContext("2d")
                    ctx.clearRect(0, 0, width, height)
                    const cx = width * 0.5
                    const cy = height * 0.5
                    const rad = hexGlow.rad

                    const halo = ctx.createRadialGradient(cx, cy, rad * 0.1, cx, cy, rad * 1.25)
                    halo.addColorStop(0, isDark ? "rgba(245, 183, 0, 0.24)" : "rgba(245, 183, 0, 0.28)")
                    halo.addColorStop(0.7, isDark ? "rgba(245, 183, 0, 0.06)" : "rgba(245, 183, 0, 0.08)")
                    halo.addColorStop(1, "rgba(245, 183, 0, 0)")
                    ctx.fillStyle = halo
                    ctx.fillRect(0, 0, width, height)

                    ctx.beginPath()
                    for (let k = 0; k < 6; ++k) {
                        const a = Math.PI / 180 * (60 * k - 30)
                        const px = cx + rad * Math.cos(a)
                        const py = cy + rad * Math.sin(a)
                        if (k === 0) ctx.moveTo(px, py)
                        else ctx.lineTo(px, py)
                    }
                    ctx.closePath()

                    ctx.fillStyle = isDark ? "rgba(245, 183, 0, 0.11)" : "rgba(245, 183, 0, 0.22)"
                    ctx.fill()
                    ctx.lineWidth = Math.max(1.4, root.height / 700)
                    ctx.strokeStyle = isDark ? "rgba(245, 183, 0, 0.85)" : "rgba(217, 150, 0, 0.78)"
                    ctx.stroke()
                }
            }

            Timer {
                interval: pulseCell.initialDelayMs
                running: root._livePulse
                repeat: false
                onTriggered: {
                    pulseCell.relocate()
                    breathAnim.start()
                }
            }

            SequentialAnimation {
                id: breathAnim
                loops: Animation.Infinite

                NumberAnimation {
                    target: pulseCell
                    property: "opacity"
                    from: 0
                    to: pulseCell.targetOpacity
                    duration: pulseCell.fadeInMs
                    easing.type: Easing.InOutSine
                }
                PauseAnimation { duration: pulseCell.holdMs }
                NumberAnimation {
                    target: pulseCell
                    property: "opacity"
                    from: pulseCell.targetOpacity
                    to: 0
                    duration: pulseCell.fadeOutMs
                    easing.type: Easing.InOutSine
                }
                PauseAnimation { duration: pulseCell.restMs }
                ScriptAction {
                    script: pulseCell.relocate()
                }
            }
        }
    }
}
