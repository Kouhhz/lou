import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Button {
    id: control
    property bool primary: false
    property string louIcon: ""
    implicitHeight: 38
    implicitWidth: Math.max(76, caption.implicitWidth + (louIcon ? 24 : 0) + 28)
    leftPadding: 14
    rightPadding: 14
    hoverEnabled: true
    contentItem: RowLayout {
        spacing: 8
        LouIcon {
            visible: !!control.louIcon
            name: control.louIcon
            tone: control.primary ? "dark" : "white"
            Layout.preferredWidth: 18
            Layout.preferredHeight: 18
        }
        Text {
            id: caption
            text: control.text
            color: !control.enabled ? "#777070" : control.primary ? "#170909" : "#eee8ea"
            font.pixelSize: 14
            font.weight: Font.DemiBold
            verticalAlignment: Text.AlignVCenter
        }
    }
    background: Rectangle {
        radius: 10
        color: !control.enabled ? "#191717" : control.primary
            ? (control.down ? "#c9000a" : control.hovered ? "#ff202a" : "#f0000c")
            : (control.down ? "#322121" : control.hovered ? "#282020" : "#191717")
        border.color: control.activeFocus ? "#ff3038" : control.primary ? "transparent" : "#392727"
    }
}
