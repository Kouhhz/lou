import QtQuick
import QtQuick.Controls
Slider {
    id: root
    padding: 0
    implicitHeight: 24
    background: Rectangle {
        x: 0
        y: (root.height - height) / 2
        width: root.width
        height: 4
        radius: 2
        color: "#333030"
        Rectangle { width: root.visualPosition * parent.width; height: parent.height; radius: 2; color: "#f0000c" }
    }
    handle: Rectangle {
        x: root.visualPosition * (root.width - width)
        y: (root.height - height) / 2
        width: root.pressed || root.hovered ? 13 : 10
        height: width
        radius: width / 2
        color: "#f0000c"
    }
}
