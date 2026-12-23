import QtQuick
import QtQuick.Controls

ComboBox {
    id: control
    implicitHeight: 40
    leftPadding: 12
    rightPadding: 32
    contentItem: Text {
        text: control.displayText
        color: "#eee8ea"
        font.pixelSize: 14
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    indicator: LouIcon {
        name: "chevron"
        tone: "muted"
        width: 16; height: 16
        x: control.width - width - 10
        anchors.verticalCenter: parent.verticalCenter
    }
    background: Rectangle {
        radius: 9
        color: "#191717"
        border.color: control.activeFocus ? "#a53b49" : "#392727"
    }
    delegate: ItemDelegate {
        required property int index
        width: control.width
        height: 36
        contentItem: Text {
            text: control.textAt(index)
            color: "#eee8ea"
            font.pixelSize: 14
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle { color: parent && parent.highlighted ? "#321b1b" : "#171313" }
    }
    popup: Popup {
        y: control.height + 4
        width: control.width
        implicitHeight: Math.min(contentItem.implicitHeight + 12, 240)
        padding: 6
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: control.popup.visible ? control.delegateModel : null
            currentIndex: control.highlightedIndex
            ScrollIndicator.vertical: ScrollIndicator {}
        }
        background: Rectangle { color: "#171313"; radius: 10; border.color: "#492b2b" }
    }
}
