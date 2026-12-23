import QtQuick
Item {
    property string name
    property string tone: "muted"
    implicitWidth: 22
    implicitHeight: 22
    Image {
        anchors.fill: parent
        source: parent.name ? "qrc:/ui/assets/icons/" + parent.name + "-" + parent.tone + ".svg" : ""
        sourceSize.width: 48
        sourceSize.height: 48
        fillMode: Image.PreserveAspectFit
        smooth: true
    }
}
