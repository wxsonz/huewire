// gui/qml/Main.qml: the window: every theme in a list, each row drawn in
// its own colours; the desktop repaints as the current row moves.
// Enter keeps the theme, Esc goes back. gui/qml/CONTRACT.md
import QtQuick
import QtQuick.Layouts

Window {
    id: root

    required property var session
    required property var themes
    readonly property alias currentIndex: list.currentIndex
    // true once the in is over (g-16; keys are ignored until then). Task
    // 063 makes it real; until then there is no in.
    property bool entered: true

    // true once Enter or Esc was taken: nothing is previewed after it
    property bool done: false

    function go(i) {
        const last = list.count - 1
        const to = Math.max(0, Math.min(last, i))
        if (root.done || to === list.currentIndex)
            return
        list.currentIndex = to
        root.session.preview(to, false)
        settle.restart()
    }

    function keep() {
        if (root.done)
            return
        root.done = true
        settle.stop()
        root.session.commit(list.currentIndex)
    }

    function back() {
        if (root.done)
            return
        root.done = true
        settle.stop()
        root.session.cancel()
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

    // the current row's theme, which the panel wears; each colour fades
    // in ~150 ms (a Behavior), never a blur or a per-row effect
    readonly property var cur: list.currentItem
    property color panelBg: root.cur ? root.cur.background : "#181818"
    property color panelFg: root.cur ? root.cur.foreground : "#d0d0d0"
    property color accent: root.cur ? root.cur.ansi[4] : "#4c78a8"
    readonly property string curName: root.cur ? root.cur.name : ""
    readonly property string curGroup: root.cur ? root.cur.group : ""
    // the foreground, half way to the panel: small and muted text
    readonly property color muted: Qt.tint(root.panelBg,
                                           Qt.alpha(root.panelFg, 0.6))

    Behavior on panelBg {
        ColorAnimation {
            duration: 150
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

    onClosing: root.back()

    Connections {
        target: root.session

        function onFinished() {
            Qt.quit()
        }
    }

    // after 400 ms without a move, the slower parts of the desktop
    Timer {
        id: settle

        interval: 400
        onTriggered: root.session.preview(list.currentIndex, true)
    }

    FocusScope {
        anchors.fill: parent
        focus: true

        Keys.onPressed: event => {
            event.accepted = true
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
                anchors.margins: -(index + 1) * 3
                radius: 12 + (index + 1) * 3
                color: Qt.rgba(0, 0, 0, 0.07)
            }
        }

        Rectangle {
            id: panel

            objectName: "panel"
            anchors.fill: parent
            anchors.margins: 16
            radius: 12
            color: root.panelBg

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                // the current theme: its name, large; its group, small
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: 16
                    Layout.leftMargin: 20
                    Layout.rightMargin: 20
                    Layout.bottomMargin: 4
                    spacing: 2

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

                        objectName: "row-" + row.index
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
                    Layout.fillWidth: true
                    Layout.leftMargin: 20
                    Layout.rightMargin: 20
                    Layout.topMargin: 4
                    visible: root.session.status !== ""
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
