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

    // rows shown in one page (PageUp, PageDown)
    function page() {
        return Math.max(1, Math.floor(list.height / list.rowHeight) - 1)
    }

    width: 420
    height: 720
    title: "huewire"
    color: "#181818"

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
            default:
                event.accepted = false
            }
        }

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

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
                        anchors.leftMargin: 16
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: 4
                        text: header.section
                        color: "#808080"
                        font.pixelSize: 12
                    }
                }

                delegate: Rectangle {
                    id: row

                    required property int index
                    required property string name
                    required property color background
                    required property color foreground
                    required property var ansi

                    width: ListView.view.width
                    height: list.rowHeight
                    color: row.background

                    // the current row: a bar and a bold name
                    Rectangle {
                        width: 4
                        height: parent.height
                        color: row.foreground
                        visible: row.index === list.currentIndex
                    }

                    Text {
                        x: 16
                        y: 9
                        width: parent.width - 32
                        text: row.name
                        color: row.foreground
                        elide: Text.ElideRight
                        font.pixelSize: 15
                        font.bold: row.index === list.currentIndex
                    }

                    Row {
                        x: 16
                        y: 34
                        spacing: 4

                        Repeater {
                            model: row.ansi

                            Rectangle {
                                required property color modelData

                                width: 14
                                height: 10
                                radius: 2
                                color: modelData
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
                Layout.margins: 8
                visible: root.session.status !== ""
                text: root.session.status
                color: "#808080"
                font.pixelSize: 12
                elide: Text.ElideRight
            }
        }
    }
}
