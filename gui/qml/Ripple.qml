// gui/qml/Ripple.qml: a circle of colour that floods its parent (g-16).
// gui/qml/CONTRACT.md. Not built yet (task 062): start() only emits done.
import QtQuick

Item {
    id: ripple

    property bool running: false

    signal done

    function start(cx, cy, colour, ms) {
        void cx
        void cy
        void colour
        void ms
        ripple.done()
    }

    function clear() {
        ripple.visible = false
    }

    objectName: "ripple"
    anchors.fill: parent
    clip: true
}
