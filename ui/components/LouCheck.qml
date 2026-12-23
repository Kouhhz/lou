import QtQuick
import QtQuick.Controls

CheckBox {
    id: control
    spacing: 10
    indicator: Rectangle {
        implicitWidth: 20
        implicitHeight: 20
        x: control.leftPadding
        anchors.verticalCenter: parent.verticalCenter
        radius: 6
        color: control.checked ? "#f0000c" : "#191515"
        border.color: control.activeFocus ? "#ff3038" : "#593333"
        Text {
            anchors.centerIn: parent
            text: "✓"
            visible: control.checked
            color: "#170909"
            font.bold: true
        }
    }
    contentItem: Text {
        leftPadding: control.indicator.width + control.spacing
        text: control.text
        color: "#eee8ea"
        font.pixelSize: 14
        verticalAlignment: Text.AlignVCenter
    }
}
