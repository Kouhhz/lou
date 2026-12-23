import QtQuick
import QtQuick.Controls

TextField {
    id: control
    implicitHeight: 40
    color: "#f2edf0"
    placeholderTextColor: "#92878c"
    selectionColor: "#a63243"
    font.pixelSize: 14
    selectByMouse: true
    leftPadding: 12
    rightPadding: 12
    background: Rectangle {
        radius: 9
        color: "#111010"
        border.color: control.activeFocus ? "#a53b49" : "#352929"
    }
}
