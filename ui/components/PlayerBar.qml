import QtQuick
import QtQuick.Layouts
Rectangle {
    id: root
    signal showQueue()
    color: "#141212"
    border.color: "#392727"
    function time(ms) {
        let s = Math.floor(Math.max(0,ms) / 1000)
        return String(Math.floor(s/60)).padStart(2,"0") + ":" + String(s%60).padStart(2,"0")
    }
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 20
        anchors.rightMargin: 20
        anchors.topMargin: 10
        anchors.bottomMargin: 10
        spacing: 14
        RowLayout {
            Layout.preferredWidth: 260
            Layout.minimumWidth: 150
            Layout.maximumWidth: 300
            spacing: 10
            Rectangle {
                Layout.preferredWidth: 64
                Layout.preferredHeight: 64
                radius: 7
                color: "#181818"
                clip: true
                Image { anchors.fill: parent; source: player.current.cover; fillMode: Image.PreserveAspectCrop }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 3
                Text { text: player.current.title || "Sin canción"; color: "#f2f2f2"; font.pixelSize: 15; font.weight: Font.DemiBold; elide: Text.ElideRight; Layout.fillWidth: true }
                Text { text: player.current.artist || ""; color: "#929292"; font.pixelSize: 13; elide: Text.ElideRight; Layout.fillWidth: true }
            }
            IconButton {
                icon: "heart"
                tone: player.current.favorite ? "red" : "muted"
                label: "Marcar como favorito"
                implicitWidth: 26
                onClicked: player.toggleFavorite(player.current.id)
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.maximumWidth: 660
            spacing: 2
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 10
                IconButton { icon: "shuffle"; tone: player.shuffled ? "red" : "muted"; label: "Aleatorio"; onClicked: player.shuffled = !player.shuffled }
                IconButton { icon: "prev"; label: "Anterior"; onClicked: player.previous() }
                IconButton { icon: player.playing ? "pause" : "play"; accent: true; label: "Reproducir o pausar"; onClicked: player.toggle() }
                IconButton { icon: "next"; label: "Siguiente"; onClicked: player.next() }
                IconButton { icon: "repeat"; tone: player.repeatMode ? "red" : "muted"; label: player.repeatMode === 1 ? "Repetir canción" : player.repeatMode === 2 ? "Repetir lista" : "Repetir"; onClicked: player.repeatMode = (player.repeatMode + 1) % 3 }
                Text { visible: player.repeatMode === 1; text: "1"; color: "#f0000c"; font.pixelSize: 11 }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 9
                Text { text: root.time(player.position); color: "#a9a9a9"; font.pixelSize: 12 }
                LouSlider {
                    Layout.fillWidth: true
                    from: 0; to: Math.max(1, player.duration)
                    value: player.position
                    enabled: !player.current.demo && player.duration > 0
                    onMoved: player.seek(value)
                }
                Text { text: root.time(player.duration); color: "#a9a9a9"; font.pixelSize: 12 }
            }
        }
        Item { Layout.fillWidth: true; Layout.minimumWidth: 0 }
        RowLayout {
            spacing: 5
            IconButton {
                icon: player.volume > 0 ? "volume" : "mute"
                label: "Silenciar"
                onClicked: player.volume = player.volume > 0 ? 0 : 0.7
            }
            LouSlider {
                Layout.preferredWidth: 92
                Layout.maximumWidth: 100
                from: 0; to: 1
                value: player.volume
                onMoved: player.volume = value
            }
            IconButton { icon: "queue"; label: "Cola de reproducción"; onClicked: root.showQueue() }
        }
    }
}
