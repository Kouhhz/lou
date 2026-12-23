import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
Item {
    id: root
    property string title
    property string description: ""
    property var items: []
    property bool importAction: false
    property bool playlistAction: false
    property bool playlistActive: false
    property bool playlistPlaying: false
    property int sortIndex: sortBox.currentIndex
    property string artistFilter: artistField.text
    property string albumFilter: albumField.text
    signal playItem(var item, var list)
    signal menuItem(var item, real x, real y)
    signal importRequested()
    signal folderRequested()
    signal mediaRequested()
    signal addTracksRequested()
    signal playlistPlaybackRequested()
    signal deleteRequested(var item)
    property bool filtersOpen: false
    function time(ms) {
        let s = Math.floor((ms || 0) / 1000)
        return String(Math.floor(s/60)).padStart(2,"0") + ":" + String(s%60).padStart(2,"0")
    }
    ColumnLayout {
        anchors.fill: parent
        spacing: 12
        RowLayout {
            Layout.fillWidth: true
            Text { text: root.title; color: "#f2f2f2"; font.pixelSize: 28; font.weight: Font.DemiBold; Layout.fillWidth: true }
            LouButton {
                visible: root.playlistAction
                text: "Añadir música"
                onClicked: root.addTracksRequested()
            }
            IconButton {
                visible: root.playlistAction
                icon: root.playlistPlaying ? "pause" : "play"
                accent: true
                iconSize: 24
                label: root.playlistPlaying ? "Pausar" : root.playlistActive ? "Reanudar" : "Reproducir playlist aleatoriamente"
                enabled: root.items.length > 0
                onClicked: root.playlistPlaybackRequested()
            }
            LouButton {
                visible: root.importAction
                text: root.filtersOpen ? "Ocultar filtros" : (artistField.text || albumField.text || sortBox.currentIndex ? "Filtros activos" : "Filtros")
                onClicked: root.filtersOpen = !root.filtersOpen
            }
            LouButton {
                id: importButton
                visible: root.importAction
                text: "Importar"
                primary: true
                onClicked: importMenu.open()
                Menu {
                    id: importMenu
                    parent: importButton
                    x: importButton.width - width
                    y: importButton.height + 5
                    width: 190
                    padding: 6
                    background: Rectangle { color: "#171313"; radius: 10; border.color: "#492b2b" }
                    LouMenuItem { text: "Medio"; onTriggered: root.mediaRequested() }
                    LouMenuItem { text: "Carpeta"; onTriggered: root.folderRequested() }
                    LouMenuItem { text: "Archivos"; onTriggered: root.importRequested() }
                }
            }
        }
        RowLayout {
            visible: root.importAction && root.filtersOpen
            Layout.fillWidth: true
            LouCombo {
                id: sortBox
                model: ["Fecha de incorporación", "Nombre", "Duración"]
            }
            LouField { id: artistField; Layout.fillWidth: true; placeholderText: "Filtrar artista" }
            LouField { id: albumField; Layout.fillWidth: true; placeholderText: "Filtrar álbum" }
            LouButton {
                text: "Restablecer"
                enabled: !!artistField.text || !!albumField.text || sortBox.currentIndex !== 0
                onClicked: { artistField.clear(); albumField.clear(); sortBox.currentIndex = 0 }
            }
        }
        Text { text: root.description; color: "#929292"; font.pixelSize: 14; visible: text.length > 0; wrapMode: Text.Wrap; Layout.fillWidth: true }
        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 5
            model: root.items
            ScrollIndicator.vertical: ScrollIndicator {}
            delegate: Rectangle {
                required property var modelData
                required property int index
                width: list.width
                height: 62
                radius: 10
                color: mouse.containsMouse ? "#281d1d" : "#151313"
                border.color: mouse.containsMouse ? "#513030" : "#252121"
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 7
                    spacing: 12
                    Image { source: modelData.cover; Layout.preferredWidth: 48; Layout.preferredHeight: 48; fillMode: Image.PreserveAspectCrop }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Text { text: modelData.title; color: "#f2f2f2"; font.pixelSize: 15; elide: Text.ElideRight; Layout.fillWidth: true }
                        Text { text: modelData.artist + (modelData.demo ? " · Muestra" : ""); color: "#929292"; font.pixelSize: 12; elide: Text.ElideRight; Layout.fillWidth: true }
                    }
                    Text { text: modelData.length ? root.time(modelData.length) : "—"; color: "#929292"; font.pixelSize: 13 }
                    IconButton {
                        icon: "trash"; label: "Eliminar del dispositivo"; tone: "muted"
                        onClicked: root.deleteRequested(modelData)
                    }
                    IconButton {
                        id: moreButton
                        icon: "more"; label: "Opciones"
                        onClicked: {
                            let point = moreButton.mapToItem(null, moreButton.width / 2, moreButton.height / 2)
                            root.menuItem(modelData, point.x, point.y)
                        }
                    }
                }
                MouseArea {
                    id: mouse
                    anchors.fill: parent
                    anchors.rightMargin: 88
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.playItem(modelData, root.items)
                }
            }
            Text {
                anchors.centerIn: parent
                visible: root.items.length === 0
                text: "Todavía no hay canciones aquí."
                color: "#929292"
                font.pixelSize: 15
            }
        }
    }
}
