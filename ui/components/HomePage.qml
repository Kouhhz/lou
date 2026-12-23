import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
Item {
    id: root
    signal openPage(string page)
    signal openPlaylist(var item)
    signal playItem(var item, var list)
    signal itemMenu(var item, bool playlist, real x, real y)
    signal deleteRequested(var item)
    function countPlaylists() {
        return player.playlists.map(function(p) {
            return Object.assign({}, p, {count: player.playlistTracks(p.id).length})
        })
    }
    Flickable {
        id: scroll
        anchors.fill: parent
        contentWidth: width
        contentHeight: body.implicitHeight + 28
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollIndicator.vertical: ScrollIndicator {}
        ColumnLayout {
            id: body
            width: scroll.width
            spacing: root.height < 560 ? 18 : 28
            SectionHeading {
                title: "Sigue reproduciendo"
                Layout.fillWidth: true
                onMoreClicked: root.openPage("Recientes")
            }
            Rectangle {
                id: hero
                Layout.fillWidth: true
                Layout.preferredHeight: root.height < 560 ? 110 : 132
                radius: 12
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0; color: "#271717" }
                    GradientStop { position: 1; color: "#151313" }
                }
                border.color: "#422a2a"
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 18
                    Rectangle {
                        Layout.preferredWidth: 150
                        Layout.maximumWidth: 150
                        Layout.fillHeight: true
                        color: "#181818"
                        radius: 8
                        clip: true
                        Image { anchors.fill: parent; source: player.current.cover; fillMode: Image.PreserveAspectCrop }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 5
                        RowLayout {
                            spacing: 8
                            Text {
                                text: player.current.title || "Sin reproducción"
                                color: "#f2f2f2"
                                font.pixelSize: 23
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                                Layout.maximumWidth: 220
                            }
                            Rectangle {
                                visible: !!player.current.demo
                                color: "#241313"
                                radius: 4
                                implicitWidth: tag.implicitWidth + 12
                                implicitHeight: 20
                                Text { id: tag; anchors.centerIn: parent; text: "MUESTRA"; color: "#d48388"; font.pixelSize: 9; font.weight: Font.DemiBold; font.letterSpacing: 1 }
                            }
                        }
                        Text { text: player.current.artist || ""; color: "#929292"; font.pixelSize: 15 }
                        Item { Layout.preferredHeight: 2 }
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.maximumWidth: 440
                            height: 4
                            radius: 2
                            color: "#292929"
                            Rectangle {
                                width: player.duration > 0 ? parent.width * player.position / player.duration : 0
                                height: parent.height
                                color: "#f0000c"
                                radius: 2
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Layout.maximumWidth: 440
                            Text { text: root.formatTime(player.position); color: "#b5b5b5"; font.pixelSize: 12 }
                            Item { Layout.fillWidth: true }
                            Text { text: root.formatTime(player.duration); color: "#b5b5b5"; font.pixelSize: 12 }
                        }
                    }
                    IconButton { icon: player.playing ? "pause" : "play"; accent: true; implicitWidth: 52; implicitHeight: 52; iconSize: 24; label: "Reproducir o pausar"; onClicked: player.toggle() }
                }
            }
            CardShelf {
                title: "Tus playlists"
                Layout.fillWidth: true
                playlists: true
                items: root.countPlaylists()
                onMoreClicked: root.openPage("Playlists")
                onItemClicked: function(item) { root.openPlaylist(item) }
                onItemMenu: function(item, x, y) { root.itemMenu(item, true, x, y) }
            }
            CardShelf {
                title: "Más escuchadas"
                Layout.fillWidth: true
                items: player.popular
                onMoreClicked: root.openPage("Más escuchadas")
                onItemClicked: function(item) { root.playItem(item, player.popular) }
                onItemMenu: function(item, x, y) { root.itemMenu(item, false, x, y) }
                onDeleteRequested: function(item) { root.deleteRequested(item) }
            }
            SectionHeading {
                visible: player.recent.length === 0
                title: "Reproducidas recientemente"
                showMore: false
                Layout.fillWidth: true
            }
            Rectangle {
                visible: player.recent.length === 0
                Layout.fillWidth: true
                Layout.preferredHeight: 60
                radius: 9
                color: "#111111"
                border.color: "#282525"
                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: 16
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Tus próximas reproducciones aparecerán aquí."
                    color: "#929292"
                    font.pixelSize: 14
                }
            }
            CardShelf {
                visible: player.recent.length > 0
                title: "Reproducidas recientemente"
                Layout.fillWidth: true
                items: player.recent
                onMoreClicked: root.openPage("Recientes")
                onItemClicked: function(item) { root.playItem(item, player.recent) }
                onItemMenu: function(item, x, y) { root.itemMenu(item, false, x, y) }
                onDeleteRequested: function(item) { root.deleteRequested(item) }
            }
            CardShelf {
                visible: player.recommended.length > 0
                title: "Recomendadas del día"
                Layout.fillWidth: true
                items: player.recommended
                onMoreClicked: root.openPage("Recomendadas")
                onItemClicked: function(item) { root.playItem(item, player.recommended) }
                onItemMenu: function(item, x, y) { root.itemMenu(item, false, x, y) }
                onDeleteRequested: function(item) { root.deleteRequested(item) }
            }
            CardShelf {
                title: "Tus favoritos"
                Layout.fillWidth: true
                items: player.tracks.filter(function(t) { return t.favorite })
                onMoreClicked: root.openPage("Favoritos")
                onItemClicked: function(item) { root.playItem(item, player.tracks) }
                onItemMenu: function(item, x, y) { root.itemMenu(item, false, x, y) }
                onDeleteRequested: function(item) { root.deleteRequested(item) }
            }
        }
    }
    function formatTime(ms) {
        let seconds = Math.floor(Math.max(0, ms) / 1000)
        return String(Math.floor(seconds / 60)).padStart(2, "0") + ":" + String(seconds % 60).padStart(2, "0")
    }
}
