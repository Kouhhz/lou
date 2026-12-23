import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
Rectangle {
    id: root
    property var dataItem
    property bool playlist: false
    property string subtitle: ""
    signal activated()
    signal menuRequested(real x, real y)
    signal deleteRequested()
    radius: 12
    color: hoverArea.containsMouse ? "#261c1c" : "#151313"
    border.color: hoverArea.containsMouse ? "#633737" : "#302525"
    clip: true
    implicitHeight: art.height + 60
    Rectangle {
        id: art
        width: parent.width
        height: Math.round(width * 0.56)
        color: "#181818"
        radius: 8
        clip: true
        Image {
            anchors.fill: parent
            source: root.dataItem ? root.dataItem.cover : ""
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            sourceSize.width: 500
        }
        Rectangle {
            anchors.fill: parent
            color: "#22000000"
            visible: hoverArea.containsMouse
        }
        Rectangle {
            width: 40; height: 40; radius: 20
            color: "#f0000c"
            anchors.right: parent.right; anchors.bottom: parent.bottom
            anchors.margins: 10
            visible: hoverArea.containsMouse && !root.playlist
            LouIcon { name: "play"; tone: "dark"; width: 20; height: 20; anchors.centerIn: parent }
        }
    }
    Rectangle {
        anchors.fill: parent
        radius: 12
        color: "transparent"
        border.color: hoverArea.containsMouse ? "#633737" : "#302525"
        z: 2
    }
    Rectangle {
        visible: root.playlist && root.dataItem && root.dataItem.favorite
        z: 3
        anchors.top: parent.top; anchors.right: parent.right; anchors.margins: 8
        width: 26; height: 26; radius: 13; color: "#171111"
        LouIcon { name: "heart"; tone: "red"; width: 15; height: 15; anchors.centerIn: parent }
    }
    MouseArea {
        id: hoverArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.activated()
    }
    Column {
        anchors.left: parent.left; anchors.leftMargin: 12
        anchors.right: menu.left; anchors.rightMargin: 3
        anchors.bottom: parent.bottom; anchors.bottomMargin: 10
        spacing: 3
        Text {
            width: parent.width
            text: root.dataItem ? root.dataItem.title : ""
            color: "#f2f2f2"
            font.pixelSize: 15
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }
        Text {
            width: parent.width
            text: root.subtitle
            color: "#929292"
            font.pixelSize: 13
            elide: Text.ElideRight
        }
    }
    Item {
        id: menu
        z: 3
        width: 30; height: 40
        anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.bottomMargin: 8
        LouIcon { name: "more"; width: 16; height: 16; anchors.centerIn: parent }
        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: {
            let point = menu.mapToItem(null, menu.width / 2, menu.height / 2)
            root.menuRequested(point.x, point.y)
        } }
    }
    IconButton {
        visible: !root.playlist
        z: 4
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 6
        icon: "trash"
        iconSize: 17
        tone: "muted"
        label: "Eliminar del dispositivo"
        onClicked: root.deleteRequested()
    }
}
