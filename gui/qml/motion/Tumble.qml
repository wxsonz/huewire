// gui/qml/motion/Tumble.qml: the in and the out as cheap physics (g-16):
// a stack of cards that grows and shrinks through one hole. In: every
// card rushes the hole at once and they jam in the doorway; each one that
// squeezes through pushes the cards on its side out by a row. Out: each
// card falls back into the hole and leaves to the right while its side
// closes in. Cards knock into each other, and two in the wrong order
// squeeze past each other; random on purpose. gui/qml/motion/CONTRACT.md
import QtQuick

Item {
    id: tumble

    // springs: stiffness (1/s^2) and damping ratio; x: into the column,
    // y: to the card's place, r: rotation (degrees) back to level
    readonly property real kx: 420
    readonly property real zx: 0.7
    readonly property real ky: 260
    readonly property real kr: 500
    readonly property real zr: 0.3
    // the out is quicker: its y springs this much stiffer, and a leaving
    // card leaves the hole at `exitSpeed` (px/s) and speeds up at
    // `exitAccel` (px/s^2); it no longer collides, so the next card can
    // fall in behind it
    readonly property real outStiff: 1.8
    readonly property real exitSpeed: 900
    readonly property real exitAccel: 9000
    // in: every card starts at once, queued `crowd` px apart (give or
    // take) off the right edge; in the doorway (x above `door` x the
    // entry) a card is held to the hole's row (+-`squeezePx`), drags at
    // `friction` (1/s), shakes (`jiggle`, degrees/s^2 x 60), bumps the
    // cards in the doorway front to back, and gives to no card in the
    // column; two cards in the wrong order squeeze past each other at
    // `swapPx` per step
    readonly property real crowd: 34
    readonly property real friction: 40
    readonly property real squeezePx: 6
    readonly property real jiggle: 40
    readonly property real swapPx: 2
    readonly property real door: 0.4
    // out: the gap between two cards falling (ms), give or take
    readonly property real gap: 42
    readonly property real gapJitter: 14
    // out: a card in the hole leaves once this close to it (px)
    readonly property real holePx: 10
    // at rest when every card is this close and this slow (px, px/s)
    readonly property real restPx: 1.2
    readonly property real restSpeed: 12
    // never longer than this (ms, wall clock): then it snaps
    readonly property real capMs: 1900

    property bool running: false
    // "in" or "out"
    property string mode: "in"
    // the stack's top and bottom right now (the hole's row and every card
    // on screen), in the cards' coordinates: the panel follows them
    property real reachTop: 0
    property real reachBottom: 0

    property var bodies: []
    property real entryX: 0
    property real boxW: 0
    property real boxH: 0
    property real rowH: 0
    property var slot: null
    property real started: 0
    property real last: 0
    // sim time (ms): a late frame never lets two cards fall at once
    property real simMs: 0

    // in: every card at rest in its place; out: every card gone
    signal settled

    function rand(lo, hi) {
        return lo + Math.random() * (hi - lo)
    }

    // `cards` in the order they go (in: the queue, outermost first, the
    // hole's card last; out: the reverse); each has `y` (its place, read every frame:
    // the list may still be laying out), and `simX`, `simY` (offset from
    // its place), `simRot` that this writes; `slot`: the hole's card
    function run(mode, cards, slot, entry, width, height, row) {
        tumble.mode = mode
        tumble.entryX = entry
        tumble.boxW = width
        tumble.boxH = height
        tumble.rowH = row
        tumble.slot = slot
        let at = 0
        const out = []
        for (let i = 0; i < cards.length; i++) {
            const into = mode === "in"
            const sq = tumble.squeezePx
            out.push({
                item: cards[i], ty: cards[i].y, at: at,
                // in: "live"; out: "stay", "fall", "exit", "gone"
                state: into ? "live" : "stay",
                x: into ? entry + i * tumble.crowd * tumble.rand(0.9, 1.3)
                        : 0,
                vx: into ? -tumble.rand(400, 800) : 0,
                y: into ? slot.y + tumble.rand(-sq, sq) : cards[i].y, vy: 0,
                r: 0, vr: 0, z: tumble.rand(0.32, 0.55)
            })
            at += tumble.gap + tumble.rand(-tumble.gapJitter,
                                           tumble.gapJitter)
        }
        tumble.bodies = out
        tumble.simMs = 0
        tumble.started = Date.now()
        tumble.last = tumble.started
        tumble.write()
        tumble.running = true
        clock.start()
    }

    function stop() {
        clock.stop()
        tumble.running = false
    }

    function inDoor(c) {
        return c.x >= tumble.entryX * tumble.door
    }

    // on screen: entered (in), not yet gone (out)
    function present(c) {
        return c.state === "live" || c.state === "stay" || c.state === "fall"
            || c.state === "exit"
    }

    // colliding: on screen and not on the way out
    function solid(c) {
        return tumble.present(c) && c.state !== "exit"
    }

    // where a card in the stack aims: its place, moved toward the hole by
    // the span of the cards on its side not in the stack (in: still in
    // the doorway; out: falling or gone), which are always the inner ones
    function aims() {
        const b = tumble.bodies
        const hole = tumble.slot.y
        let up = Infinity
        let down = -Infinity
        for (let i = 0; i < b.length; i++) {
            const c = b[i]
            const away = (c.state === "live" && tumble.inDoor(c))
                || c.state === "fall" || c.state === "exit"
                || c.state === "gone"
            if (!away || c.item === tumble.slot)
                continue
            if (c.ty < hole)
                up = Math.min(up, c.ty)
            else
                down = Math.max(down, c.ty)
        }
        return {
            up: isFinite(up) ? hole - up : 0,
            down: isFinite(down) ? down - hole : 0
        }
    }

    // out: the next card falls when it may, then leaves, then is gone
    function turns(t) {
        const b = tumble.bodies
        for (let i = 0; i < b.length; i++) {
            const c = b[i]
            const prev = i > 0 ? b[i - 1] : null
            if (c.state === "stay" && t >= c.at
                    && (!prev || prev.state === "exit"
                        || prev.state === "gone"))
                c.state = "fall"
            if (c.state === "fall" && Math.abs(c.y - tumble.slot.y)
                    < tumble.holePx) {
                c.state = "exit"
                c.vx = Math.max(c.vx, tumble.exitSpeed)
            }
            if (c.state === "exit" && c.x >= tumble.entryX)
                c.state = "gone"
        }
    }

    function step(h, t) {
        const b = tumble.bodies
        const hole = tumble.slot.y
        tumble.turns(t)
        const off = tumble.aims()
        const ky = tumble.mode === "out" ? tumble.ky * tumble.outStiff
                                         : tumble.ky
        for (let i = 0; i < b.length; i++) {
            const c = b[i]
            c.ty = c.item.y
            if (!tumble.present(c))
                continue
            const squeezed = c.state === "live" && tumble.inDoor(c)
            let aim = c.ty < hole ? c.ty + off.up
                : (c.ty > hole ? c.ty - off.down : hole)
            if (c.state === "fall" || c.state === "exit" || squeezed)
                aim = hole
            const ax = c.state === "exit" ? tumble.exitAccel
                : -tumble.kx * c.x - 2 * tumble.zx * Math.sqrt(tumble.kx)
                  * c.vx - (squeezed ? tumble.friction * c.vx : 0)
            const ay = -ky * (c.y - aim) - 2 * c.z * Math.sqrt(ky) * c.vy
            const ar = -tumble.kr * c.r - 2 * tumble.zr
                     * Math.sqrt(tumble.kr) * c.vr
            c.vx += ax * h
            c.vy += ay * h
            c.vr += ar * h
            if (squeezed)
                c.vr += tumble.rand(-1, 1) * tumble.jiggle * 60 * h
            c.x += c.vx * h
            c.y += c.vy * h
            c.r = Math.max(-9, Math.min(9, c.r + c.vr * h))
            if (squeezed && Math.abs(c.y - hole) > tumble.squeezePx) {
                c.y = hole + (c.y > hole ? 1 : -1) * tumble.squeezePx
                c.vy = 0
            }
        }
        for (let i = 0; i < b.length; i++) {
            for (let j = i + 1; j < b.length; j++) {
                if (tumble.solid(b[i]) && tumble.solid(b[j]))
                    tumble.collide(b[i], b[j])
            }
        }
    }

    // two in the doorway, `a` ahead in the queue: the one behind shoves
    function shove(a, b) {
        const gap = b.x - a.x
        if (gap >= tumble.crowd)
            return
        const p = tumble.crowd - gap
        a.x -= p * 0.4
        b.x += p * 0.6
        const closing = b.vx - a.vx
        if (closing >= 0)
            return
        const j = -(1 + tumble.rand(0.3, 0.8)) * closing / 2
        a.vx -= j
        b.vx += j
        a.vr += tumble.rand(-1, 1) * j * 0.1
        b.vr += tumble.rand(-1, 1) * j * 0.1
    }

    function collide(a, b) {
        if (tumble.mode === "in" && tumble.inDoor(a) && tumble.inDoor(b)) {
            tumble.shove(a, b)
            return
        }
        const dy = b.y - a.y
        const oy = tumble.boxH - Math.abs(dy)
        const ox = tumble.boxW - Math.abs(b.x - a.x)
        if (oy <= 0 || ox <= 0)
            return
        // pushed toward their places' order; the wrong way round, they
        // squeeze past each other a little each step
        const n = b.ty > a.ty ? 1 : -1
        const d = dy * n
        const fix = d > 0 ? oy : Math.min(tumble.boxH - d, tumble.swapPx)
        // how much each one gives: a card in the doorway gives nothing
        let ga = tumble.inDoor(a) ? 0 : 1
        let gb = tumble.inDoor(b) ? 0 : 1
        if (ga + gb === 0) {
            ga = 1
            gb = 1
        }
        a.y -= n * fix * ga / (ga + gb)
        b.y += n * fix * gb / (ga + gb)
        const closing = (b.vy - a.vy) * n
        if (closing >= 0)
            return
        const j = -(1 + tumble.rand(0.3, 0.8)) * closing / (ga + gb)
        a.vy -= n * j * ga
        b.vy += n * j * gb
        // the jank: a knock spins and shoves each card a little sideways
        a.vr += tumble.rand(-1, 1) * j * ga * 0.35
        b.vr += tumble.rand(-1, 1) * j * gb * 0.35
        a.vx += tumble.rand(-1, 1) * j * ga * 0.2
        b.vx += tumble.rand(-1, 1) * j * gb * 0.2
    }

    function write() {
        const b = tumble.bodies
        let top = tumble.slot.y
        let bottom = tumble.slot.y + tumble.rowH
        for (let i = 0; i < b.length; i++) {
            const c = b[i]
            if (c.state === "gone")
                c.x = tumble.entryX
            c.item.simX = c.x
            c.item.simY = c.y - c.ty
            c.item.simRot = c.r
            if (tumble.present(c)) {
                top = Math.min(top, c.y)
                bottom = Math.max(bottom, c.y + tumble.rowH)
            }
        }
        tumble.reachTop = top
        tumble.reachBottom = bottom
    }

    function resting() {
        const b = tumble.bodies
        for (let i = 0; i < b.length; i++) {
            const c = b[i]
            if (tumble.mode === "out" ? c.state !== "gone"
                    : (c.state !== "live" || Math.abs(c.x) > tumble.restPx
                       || Math.abs(c.y - c.ty) > tumble.restPx
                       || Math.abs(c.r) > 0.2
                       || Math.abs(c.vx) + Math.abs(c.vy)
                          > tumble.restSpeed))
                return false
        }
        return true
    }

    function frame() {
        const now = Date.now()
        const dt = Math.min((now - tumble.last) / 1000, 1 / 30)
        tumble.last = now
        const n = Math.max(1, Math.ceil(dt * 240))
        for (let s = 0; s < n; s++) {
            tumble.simMs += dt * 1000 / n
            tumble.step(dt / n, tumble.simMs)
        }
        if (tumble.resting() || now - tumble.started > tumble.capMs) {
            const b = tumble.bodies
            for (let i = 0; i < b.length; i++) {
                b[i].state = tumble.mode === "out" ? "gone" : "live"
                b[i].x = tumble.mode === "out" ? tumble.entryX : 0
                b[i].y = b[i].ty
                b[i].r = 0
            }
            tumble.write()
            tumble.stop()
            tumble.settled()
            return
        }
        tumble.write()
    }

    Timer {
        id: clock

        interval: 16
        repeat: true
        onTriggered: tumble.frame()
    }
}
