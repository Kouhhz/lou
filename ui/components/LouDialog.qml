import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
Dialog {
    id: control
    property string confirmText: ""
    property string cancelText: ""
    padding: 16
    header: Item {
        implicitHeight: control.title ? 42 : 0
        Text {
            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            text: control.title
            color: "#f2edf0"
            font.pixelSize: 19
            font.weight: Font.DemiBold
        }
    }
    footer: Item {
        implicitHeight: control.confirmText ? 56 : 0
        visible: !!control.confirmText
        RowLayout {
            anchors.fill: parent
            anchors.margins: 8
            Item { Layout.fillWidth: true }
            LouButton {
                visible: !!control.cancelText
                text: control.cancelText
                onClicked: control.reject()
            }
            LouButton {
                text: control.confirmText
                primary: true
                onClicked: control.accept()
            }
        }
    }
    background: Rectangle {
        color: "#151313"
        radius: 12
        border.color: "#482c2c"
        border.width: 1
    }
    transformOrigin: Popup.Center
    enter: Transition {
        ParallelAnimation {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 150 }
            NumberAnimation { property: "scale"; from: 0.97; to: 1; duration: 170; easing.type: Easing.OutCubic }
        }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 100 }
    }
}
