// gui/qml/motion/Ripple.qml: a circle of colour that floods its parent (g-16).
// gui/qml/motion/CONTRACT.md.
import QtQuick

Item {
    id: ripple

    property bool running: false

    signal done

    function start(cx, cy, colour, ms) {
        const dx = Math.max(Math.abs(cx), Math.abs(ripple.width - cx))
        const dy = Math.max(Math.abs(cy), Math.abs(ripple.height - cy))
        const reach = Math.hypot(dx, dy)

        anim.stop()
        circle.centerX = cx
        circle.centerY = cy
        circle.color = colour
        circle.r = 0
        ripple.visible = true
        if (ms <= 0) {
            circle.r = reach
            ripple.running = false
            ripple.done()
            return
        }
        anim.to = reach
        anim.duration = ms
        ripple.running = true
        anim.start()
    }

    function clear() {
        anim.stop()
        ripple.running = false
        ripple.visible = false
    }

    objectName: "ripple"
    anchors.fill: parent
    clip: true
    visible: false

    Rectangle {
        id: circle

        property real centerX: 0
        property real centerY: 0
        property real r: 0

        objectName: "circle"
        x: circle.centerX - circle.r
        y: circle.centerY - circle.r
        width: circle.r * 2
        height: circle.r * 2
        radius: circle.r
    }

    NumberAnimation {
        id: anim

        target: circle
        property: "r"
        from: 0
        easing.type: Easing.OutQuad
        onFinished: {
            ripple.running = false
            ripple.done()
        }
    }
}
