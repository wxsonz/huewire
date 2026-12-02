// gui/qml/Main.qml: the window: every theme in a list, each row drawn in
// its own colours; the desktop repaints as the current row moves.
// Enter keeps the theme, Esc goes back; the window slides in and out row
// by row from the current card (g-16). gui/qml/CONTRACT.md
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import "motion"

Window {
    id: root

    required property var session
    required property var themes
    readonly property alias currentIndex: list.currentIndex
    // true once the last rank has landed (keys are ignored until then)
    property bool entered: false

    // true once Enter or Esc was taken: nothing is previewed after it
    property bool done: false

    // the motion's state: "wait" (first frame not drawn), "in", "idle",
    // "out". A card, the header or the status line has a rank (arrival
    // order); it is on screen once its rank is below `shown`, the count
    // of ranks that have started to arrive (in) or not yet left (out).
    property string phase: "wait"
    property int shown: 0
    // the highest rank of a card in view: the header comes after it, the
    // status line after that
    property int lastRank: 0
    // the out has run its course; session.finished came
    property bool outOver: false
    property bool finishedSeen: false
    readonly property int slideMs: root.phase === "out" ? 180 : 240
    readonly property int slideEasing: root.phase === "out"
                                       ? Easing.InCubic : Easing.OutCubic
    // the panel's top and bottom edge, in the focus scope; it grows to
    // the cards that have started to arrive and shrinks as they leave
    property real panelTop: root.physics ? root.held(true)
                                         : root.extent(true)
    property real panelBottom: root.physics ? root.held(false)
                                            : root.extent(false)
    // the in's cards are Tumble's (their simX, simY, simRot), not slid
    property bool physics: false

    // the flood / bloom state: "", "move", "bloom-accent", "bloom-bg"
    property string floodStage: ""
    property color floodColour: "#181818"
    property color floodBg: "#181818"
    property bool floodPending: false

    function cardCenter() {
        if (root.cur)
            return root.cur.mapToItem(panel, root.cur.width / 2,
                                      root.cur.height / 2)
        return list.mapToItem(panel, list.width / 2, list.height / 2)
    }

    function startFlood(stage, colour, ms) {
        const pt = root.cardCenter()
        root.floodStage = stage
        root.floodColour = colour
        flood.start(pt.x, pt.y, colour, ms)
    }

    function go(i) {
        const last = list.count - 1
        const to = Math.max(0, Math.min(last, i))
        if (root.done || to === list.currentIndex)
            return
        // freeze panelBg at its current colour until the flood finishes
        const prevBg = root.panelBg
        root.panelBg = prevBg
        list.currentIndex = to
        root.session.preview(to, false)
        settle.restart()
        if (root.cur)
            root.startFlood("move", root.cur.background, 260)
        else
            root.floodPending = true
    }

    function keep() {
        if (root.done)
            return
        root.done = true
        root.floodPending = false
        settle.stop()
        root.session.commit(list.currentIndex)
        const bg = root.cur ? root.cur.background : root.panelBg
        const ac = root.cur ? root.cur.ansi[4] : root.accent
        root.panelBg = root.panelBg
        root.floodBg = bg
        root.startFlood("bloom-accent", ac, 420)
    }

    function back() {
        if (root.done)
            return
        root.done = true
        root.floodPending = false
        settle.stop()
        root.floodStage = ""
        flood.clear()
        root.session.cancel()
        root.leave()
    }

    // where the header or the status line (by its rank) sits
    function slid(rank) {
        return root.phase === "idle" || rank < root.shown ? 0 : root.width
    }

    // the cards in view: their delegates, each with an arrivalRank
    function seen() {
        const top = list.mapToItem(scope, 0, 0).y
        const kids = list.contentItem.children
        const out = []
        for (let i = 0; i < kids.length; i++) {
            const y = kids[i].mapToItem(scope, 0, 0).y
            if (kids[i].arrivalRank !== undefined && y + kids[i].height > top
                    && y < top + list.height)
                out.push(kids[i])
        }
        return out
    }

    // the panel's top (or bottom) edge while `shown` ranks are on screen:
    // it holds the current card and every card, header and status line
    // of those ranks
    function extent(wantTop) {
        const mid = scope.height / 2
        const edgeTop = 16
        const edgeBottom = scope.height - 16
        if (root.phase === "wait")
            return wantTop ? mid - list.rowHeight / 2 : mid + list.rowHeight / 2
        if (root.phase === "idle")
            return wantTop ? edgeTop : edgeBottom
        const upto = Math.max(root.shown, 1)
        const top = list.mapToItem(scope, 0, 0).y
        const cards = root.seen()
        let edge = wantTop ? Infinity : -Infinity
        for (let i = 0; i < cards.length; i++) {
            if (cards[i].arrivalRank >= upto)
                continue
            const y = cards[i].mapToItem(scope, 0, 0).y
            edge = wantTop ? Math.min(edge, Math.max(y, top))
                           : Math.max(edge, Math.min(y + cards[i].height,
                                                     top + list.height))
        }
        if (upto > root.lastRank + 1 && wantTop)
            edge = edgeTop
        if (upto > root.lastRank + 2 && !wantTop)
            edge = edgeBottom
        return isFinite(edge) ? edge : mid
    }

    // the panel's edge while Tumble has the cards: the stack's edge right
    // now, or the screen's edge while the header (top) or status line is in
    function held(wantTop) {
        const top = list.mapToItem(scope, 0, 0).y
        const into = list.contentItem
        if (wantTop)
            return root.shown > root.lastRank + 1 ? 16
                : Math.max(top, into.mapToItem(scope, 0, tumble.reachTop).y)
        return root.shown > root.lastRank + 2 ? scope.height - 16
            : Math.min(top + list.height,
                       into.mapToItem(scope, 0, tumble.reachBottom).y)
    }

    // one more rank arrives (in) or starts to leave (out)
    function tick() {
        if (root.phase === "in") {
            root.shown += 1
            if (root.shown >= root.lastRank + 3) {
                rankStep.stop()
                landing.restart()
            }
        } else {
            root.shown = Math.max(root.lastRank + 1, root.shown - 1)
            if (root.shown === root.lastRank + 1) {
                rankStep.stop()
                landing.restart()
            }
        }
    }

    // every card through the current card's hole, the outermost first,
    // each pushing its side out a row (the stack grows from the hole), the
    // current one last; the header and status line slide in at rest
    function begin() {
        const cards = root.seen()
        root.lastRank = cards.reduce(
            (high, card) => Math.max(high, card.arrivalRank), 0)
        root.phase = "in"
        if (!root.cur || cards.length === 0) {
            rankStep.start()
            root.tick()
            return
        }
        cards.sort((a, b) => b.arrivalRank - a.arrivalRank)
        tumble.run("in", cards, root.cur, root.width, list.width - 20,
                   list.rowHeight - 4, list.rowHeight)
        root.physics = true
    }

    // the in reversed: the status line and header slide out, then the
    // current card leaves through the hole and every other card follows,
    // innermost first, its side closing in a row behind it
    function leave() {
        rankStep.stop()
        landing.stop()
        const wasIn = tumble.running || root.phase === "wait"
        tumble.stop()
        root.lastRank = root.seen().reduce(
            (high, card) => Math.max(high, card.arrivalRank), 0)
        if (root.phase === "idle")
            root.shown = root.lastRank + 3
        root.phase = "out"
        if (wasIn) {
            root.shown = root.lastRank + 1
            root.tumbleOut()
            return
        }
        rankStep.start()
        root.tick()
    }

    function tumbleOut() {
        const cards = root.seen()
        if (!root.cur || cards.length === 0) {
            root.outOver = true
            root.quitWhenBoth()
            return
        }
        cards.sort((a, b) => a.arrivalRank - b.arrivalRank)
        tumble.run("out", cards, root.cur, root.width, list.width - 20,
                   list.rowHeight - 4, list.rowHeight)
        root.physics = true
    }

    // Qt.quit() once the out is over and session.finished came
    function quitWhenBoth() {
        if (root.outOver && root.finishedSeen)
            Qt.quit()
    }

    function toggleFav() {
        if (root.done || !root.cur)
            return
        const op = root.cur.mark === "fav" ? "unfav" : "fav"
        root.session.mark(list.currentIndex, op)
    }

    function hideRow() {
        if (root.done || !root.cur)
            return
        root.session.mark(list.currentIndex, "hide")
        root.go(list.currentIndex + 1)
    }

    // rows shown in one page (PageUp, PageDown)
    function page() {
        return Math.max(1, Math.floor(list.height / list.rowHeight) - 1)
    }

    width: 420
    height: 720
    title: "huewire"
    // the panel and its shadow are drawn inside; the rest is clear
    color: "transparent"

    // the current row's theme, which the panel wears: fg and accent fade
    // in ~150 ms, while bg floods from the card via Ripple (260 ms)
    readonly property var cur: list.currentItem
    property color panelBg: root.cur ? root.cur.background : "#181818"
    property color panelFg: root.cur ? root.cur.foreground : "#d0d0d0"
    property color accent: root.cur ? root.cur.ansi[4] : "#4c78a8"
    readonly property string curName: root.cur ? root.cur.name : ""
    readonly property string curGroup: root.cur ? root.cur.group : ""
    // the foreground, half way to the panel: small and muted text
    readonly property color muted: Qt.tint(root.panelBg,
                                           Qt.alpha(root.panelFg, 0.6))

    onCurChanged: {
        if (root.floodPending && root.cur && !root.done) {
            root.floodPending = false
            root.startFlood("move", root.cur.background, 260)
        }
    }

    Behavior on panelFg {
        ColorAnimation {
            duration: 150
        }
    }

    Behavior on accent {
        ColorAnimation {
            duration: 150
        }
    }

    // the first card sets the size without a slide; each later rank grows
    Behavior on panelTop {
        enabled: root.shown > 1 && !tumble.running

        NumberAnimation {
            duration: root.slideMs
            easing.type: root.slideEasing
        }
    }

    Behavior on panelBottom {
        enabled: root.shown > 1 && !tumble.running

        NumberAnimation {
            duration: root.slideMs
            easing.type: root.slideEasing
        }
    }

    onClosing: root.back()

    Connections {
        target: root.session

        function onFinished() {
            root.finishedSeen = true
            root.quitWhenBoth()
        }
    }

    // the first frame is drawn with every row out of view: the in starts
    Connections {
        target: root
        enabled: root.phase === "wait"

        function onFrameSwapped() {
            root.begin()
        }
    }

    Tumble {
        id: tumble

        onSettled: {
            if (root.phase === "out") {
                root.outOver = true
                root.quitWhenBoth()
                return
            }
            root.shown = root.lastRank + 1
            rankStep.start()
            root.tick()
        }
    }

    // the heading's slide (its layout owns x; under it qmllint flags any x)
    Translate { id: headingSlide; x: heading.offset }

    // one rank after another: 35 ms apart in, 25 ms out
    Timer {
        id: rankStep

        interval: root.phase === "out" ? 25 : 35
        repeat: true
        onTriggered: root.tick()
    }

    // the last rank started: one slide later the in is over, or (out)
    // the header is gone and the cards tumble out
    Timer {
        id: landing

        interval: root.slideMs
        onTriggered: {
            if (root.phase === "in") {
                root.phase = "idle"
                root.physics = false
                root.entered = true
            } else if (!tumble.running) {
                root.tumbleOut()
            }
        }
    }

    // after 400 ms without a move, the slower parts of the desktop
    Timer {
        id: settle

        interval: 400
        onTriggered: root.session.preview(list.currentIndex, true)
    }

    FocusScope {
        id: scope

        anchors.fill: parent
        focus: true

        Keys.onPressed: event => {
            event.accepted = true
            // keys are ignored during the in and the out
            if (!root.entered || root.done)
                return
            switch (event.key) {
            case Qt.Key_Down:
                root.go(list.currentIndex + 1)
                break
            case Qt.Key_Up:
                root.go(list.currentIndex - 1)
                break
            case Qt.Key_PageDown:
                root.go(list.currentIndex + root.page())
                break
            case Qt.Key_PageUp:
                root.go(list.currentIndex - root.page())
                break
            case Qt.Key_Home:
                root.go(0)
                break
            case Qt.Key_End:
                root.go(list.count - 1)
                break
            case Qt.Key_Return:
            case Qt.Key_Enter:
                root.keep()
                break
            case Qt.Key_Escape:
                root.back()
                break
            case Qt.Key_F:
                root.toggleFav()
                break
            case Qt.Key_H:
                root.hideRow()
                break
            default:
                event.accepted = false
            }
        }

        // a soft shadow: a few clear rounded layers, one fill each
        Repeater {
            model: 4

            Rectangle {
                required property int index

                anchors.fill: panel
                visible: panel.visible
                anchors.margins: -(index + 1) * 3
                radius: 12 + (index + 1) * 3
                color: Qt.rgba(0, 0, 0, 0.07)
            }
        }

        Rectangle {
            id: panel

            objectName: "panel"
            x: 16
            y: root.panelTop
            width: parent.width - 32
            height: root.panelBottom - root.panelTop
            visible: root.phase !== "wait" && !root.outOver
            clip: true
            radius: 12
            color: root.panelBg

            Ripple {
                id: flood

                onDone: {
                    root.panelBg = root.floodColour
                    if (root.floodStage === "bloom-accent") {
                        root.startFlood("bloom-bg", root.floodBg, 260)
                        return
                    }
                    const wasBloom = root.floodStage === "bloom-bg"
                    root.floodStage = ""
                    flood.clear()
                    if (wasBloom)
                        root.leave()
                }
            }

            // the whole window's content stays put as the panel grows
            ColumnLayout {
                x: 0
                y: 16 - panel.y
                width: panel.width
                height: scope.height - 32
                spacing: 0

                // the current theme: its name, large; its group, small
                ColumnLayout {
                    id: heading

                    Layout.fillWidth: true
                    Layout.topMargin: 16
                    Layout.leftMargin: 20
                    Layout.rightMargin: 20
                    Layout.bottomMargin: 4
                    spacing: 2

                    property real offset: root.slid(root.lastRank + 1)

                    transform: headingSlide

                    Behavior on offset {
                        NumberAnimation {
                            duration: root.slideMs
                            easing.type: root.slideEasing
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        objectName: "title"
                        text: root.curName
                        color: root.panelFg
                        elide: Text.ElideRight
                        font.pixelSize: 24
                        font.bold: true
                    }

                    Text {
                        Layout.fillWidth: true
                        objectName: "group"
                        text: root.curGroup
                        color: root.accent
                        elide: Text.ElideRight
                        font.pixelSize: 12
                    }
                }

                ListView {
                    id: list

                    readonly property int rowHeight: 56

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    model: root.themes
                    clip: true
                    // the wheel moves the current row; nothing flicks
                    interactive: false
                    // the current row stays in the middle of the list
                    highlightRangeMode: ListView.StrictlyEnforceRange
                    preferredHighlightBegin: (height - rowHeight) / 2
                    preferredHighlightEnd: (height + rowHeight) / 2
                    highlightMoveDuration: 90

                    section.property: "group"
                    section.delegate: Item {
                        id: header

                        required property string section

                        width: ListView.view.width
                        height: 28
                        // the groups show once the cards are in place
                        opacity: root.phase === "idle" ? 1 : 0

                        Behavior on opacity {
                            NumberAnimation {
                                duration: 150
                            }
                        }

                        Text {
                            anchors.left: parent.left
                            anchors.leftMargin: 20
                            anchors.bottom: parent.bottom
                            anchors.bottomMargin: 4
                            text: header.section
                            color: root.muted
                            font.pixelSize: 11
                            font.capitalization: Font.AllUppercase
                            font.letterSpacing: 1
                        }
                    }

                    delegate: Item {
                        id: row

                        required property int index
                        required property string name
                        required property string group
                        required property string mark
                        required property color background
                        required property color foreground
                        required property var ansi

                        readonly property bool current: row.index
                                                        === list.currentIndex

                        // 0: the current card, then the one above, the one
                        // below, two above... outward
                        readonly property int arrivalRank:
                            row.index === list.currentIndex ? 0
                            : (row.index < list.currentIndex
                               ? 2 * (list.currentIndex - row.index) - 1
                               : 2 * (row.index - list.currentIndex))
                        // written by Tumble during the in and the out
                        property real simX: 0
                        property real simY: 0
                        property real simRot: 0

                        objectName: "row-" + row.index
                        x: root.physics ? row.simX
                                        : (root.phase === "wait" ? root.width
                                                                 : 0)
                        transform: Translate {
                            y: root.physics ? row.simY : 0
                        }
                        width: ListView.view.width
                        height: list.rowHeight

                        // the card, in its own theme; the current one is
                        // raised: larger, with a ring in the accent
                        Rectangle {
                            id: card

                            objectName: "card"
                            x: 10
                            y: 3
                            width: parent.width - 20
                            height: parent.height - 6
                            radius: 10
                            color: row.background
                            opacity: row.mark === "hidden" ? 0.35 : 1
                            scale: row.current ? 1.03 : 1
                            rotation: root.physics ? row.simRot : 0
                            z: row.current ? 1 : 0

                            Behavior on opacity {
                                NumberAnimation {
                                    duration: 120
                                }
                            }

                            Behavior on scale {
                                NumberAnimation {
                                    duration: 120
                                    easing.type: Easing.OutCubic
                                }
                            }

                            Rectangle {
                                anchors.fill: parent
                                radius: card.radius
                                color: "transparent"
                                border.width: 2
                                border.color: root.accent
                                opacity: row.current ? 1 : 0

                                Behavior on opacity {
                                    NumberAnimation {
                                        duration: 120
                                    }
                                }
                            }

                            Text {
                                anchors.left: parent.left
                                anchors.leftMargin: 14
                                anchors.right: markBadge.left
                                anchors.rightMargin: markBadge.width > 0 ? 8 : 0
                                y: 8
                                text: row.name
                                color: row.foreground
                                elide: Text.ElideRight
                                font.pixelSize: 15
                                font.bold: row.current
                            }

                            Item {
                                id: markBadge

                                anchors.right: parent.right
                                anchors.rightMargin: 14
                                y: 8
                                width: row.mark === "fav"
                                       ? star.implicitWidth
                                       : (row.mark === "recent"
                                          ? recent.width : 0)
                                height: 18

                                Text {
                                    id: star

                                    objectName: "star"
                                    anchors.centerIn: parent
                                    visible: row.mark === "fav"
                                    text: "\u2605"
                                    color: row.foreground
                                    font.pixelSize: 14
                                }

                                Rectangle {
                                    id: recent

                                    objectName: "recent"
                                    anchors.centerIn: parent
                                    visible: row.mark === "recent"
                                    width: recentLabel.implicitWidth + 10
                                    height: 16
                                    radius: 4
                                    color: Qt.alpha(row.foreground, 0.14)

                                    Text {
                                        id: recentLabel

                                        anchors.centerIn: parent
                                        text: "recent"
                                        color: row.foreground
                                        font.pixelSize: 10
                                    }
                                }
                            }

                            Row {
                                x: 14
                                y: 31
                                spacing: 4

                                Repeater {
                                    model: row.ansi

                                    Rectangle {
                                        required property color modelData

                                        width: 10
                                        height: 10
                                        radius: 5
                                        color: modelData
                                    }
                                }
                            }
                        }
                    }

                    Component.onCompleted: {
                        currentIndex = root.session.startIndex
                        positionViewAtIndex(currentIndex, ListView.Center)
                    }

                    WheelHandler {
                        property real turned: 0

                        // one row for each wheel notch (120 units)
                        onWheel: event => {
                            turned -= event.angleDelta.y
                            const rows = Math.trunc(turned / 120)
                            turned -= rows * 120
                            if (rows !== 0)
                                root.go(list.currentIndex + rows)
                        }
                    }
                }

                Text {
                    id: statusLine

                    property real offset: root.slid(root.lastRank + 2)

                    Layout.fillWidth: true
                    Layout.leftMargin: 20
                    Layout.rightMargin: 20
                    Layout.topMargin: 4
                    visible: root.session.status !== ""
                    transform: Translate {
                        x: statusLine.offset
                    }

                    Behavior on offset {
                        NumberAnimation {
                            duration: root.slideMs
                            easing.type: root.slideEasing
                        }
                    }
                    text: root.session.status
                    color: root.muted
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }

                // keeps the last card off the panel's rounded corners
                Item {
                    Layout.preferredHeight: 12
                }
            }
        }
    }
}
