import QtQuick
import QtQuick.Layouts
Item {
    id: root
    property string page
    signal navigate(string page)
    signal importRequested()
    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 12
        anchors.topMargin: 14
        anchors.bottomMargin: 12
        spacing: 8
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 70
            Row {
                anchors.left: parent.left; anchors.leftMargin: 12
                anchors.verticalCenter: parent.verticalCenter
                spacing: 9
                Image { source: "qrc:/ui/assets/lou-emblem.png"; width: 56; height: 56; fillMode: Image.PreserveAspectFit; anchors.verticalCenter: parent.verticalCenter }
                Text {
                    text: "Lou"
                    color: "#f2f2f2"
                    font.family: "serif"
                    font.italic: true
                    font.bold: true
                    font.pixelSize: 30
                    anchors.verticalCenter: parent.verticalCenter
                }
            }
        }
        Item { Layout.preferredHeight: 7 }
        Repeater {
            model: [
                {name:"Inicio", icon:"home"},
                {name:"Tu biblioteca", icon:"library"},
                {name:"Playlists", icon:"playlist"},
                {name:"Favoritos", icon:"heart"},
                {name:"Configuración", icon:"settings"}
            ]
            Rectangle {
                required property var modelData
                Layout.fillWidth: true
                Layout.preferredHeight: 51
                radius: 8
                color: root.page === modelData.name ? "#301818" : hover.containsMouse ? "#211919" : "transparent"
                Rectangle {
                    visible: root.page === modelData.name
                    width: 4; height: parent.height - 8; radius: 2
                    anchors.left: parent.left; anchors.verticalCenter: parent.verticalCenter
                    color: "#f0000c"
                }
                Row {
                    anchors.left: parent.left; anchors.leftMargin: 17
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 15
                    LouIcon {
                        name: modelData.icon
                        tone: root.page === modelData.name ? "red" : "muted"
                        width: 23; height: 23
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    Text {
                        text: modelData.name
                        color: root.page === modelData.name ? "#f2f2f2" : "#b7b7b7"
                        font.pixelSize: 15
                        font.weight: root.page === modelData.name ? Font.DemiBold : Font.Normal
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
                MouseArea {
                    id: hover
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.navigate(modelData.name)
                }
            }
        }
        Item { Layout.fillHeight: true }
    }
}
