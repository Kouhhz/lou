import QtQuick
Item {
    id: root
    property string icon
    property string tone: "muted"
    property string label
    property bool accent: false
    property int iconSize: 22
    signal clicked()
    implicitWidth: accent ? 48 : 36
    implicitHeight: accent ? 48 : 36
    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: root.accent ? (area.containsMouse ? "#ff3038" : "#f0000c") : (area.containsMouse ? "#242020" : "transparent")
    }
    LouIcon {
        anchors.centerIn: parent
        name: root.icon
        tone: root.accent ? "dark" : root.tone
        width: root.iconSize; height: root.iconSize
    }
    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
    Accessible.role: Accessible.Button
    Accessible.name: root.label
}
