import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
RowLayout {
    id: root
    property string title
    property bool showMore: true
    signal moreClicked()
    spacing: 12
    Rectangle { width: 4; height: 25; radius: 2; color: "#f0000c" }
    Text {
        text: root.title
        color: "#f2f2f2"
        font.pixelSize: 22
        font.weight: Font.DemiBold
        Layout.fillWidth: true
    }
    Item {
        visible: root.showMore
        implicitWidth: moreRow.implicitWidth
        implicitHeight: 32
        Row {
            id: moreRow
            anchors.centerIn: parent
            spacing: 7
            Text { text: "Ver todo"; color: "#f0000c"; font.pixelSize: 14; anchors.verticalCenter: parent.verticalCenter }
            LouIcon { name: "arrow"; tone: "red"; width: 17; height: 17; anchors.verticalCenter: parent.verticalCenter }
        }
        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.moreClicked() }
    }
}
