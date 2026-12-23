import QtQuick
import QtQuick.Controls
MenuItem {
    id: control
    implicitHeight: 38
    leftPadding: 12
    rightPadding: 12
    contentItem: Text {
        text: control.text
        color: control.enabled ? "#eeeeee" : "#777777"
        font.pixelSize: 14
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    background: Rectangle {
        radius: 6
        color: control.highlighted || control.hovered ? "#2a1515" : "transparent"
    }
}
