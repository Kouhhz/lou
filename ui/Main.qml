import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import QtQuick.Dialogs as Dialogs
import "components"

ApplicationWindow {
    id: window
    visible: true
    width: Math.min(1440, Math.max(960, Screen.desktopAvailableWidth))
    height: Math.min(900, Math.max(600, Screen.desktopAvailableHeight))
    minimumWidth: 960
    minimumHeight: 600
    title: "Lou"
    color: "#080808"
    flags: Qt.Window | Qt.FramelessWindowHint
    property string page: "Inicio"
    property var selectedPlaylist: ({})
    property var menuTarget: ({})
    property var deleteTarget: ({})
    function confirmTrackDeletion(item) {
        deleteTarget = item
        deleteTrackDialog.open()
    }
    property bool menuIsPlaylist: false
    property string query: search.text.trim()
    property string sidebarPage: page === "Detalle playlist" ? "Playlists" :
                                 ["Recientes", "Más escuchadas", "Recomendadas", "Cola"].indexOf(page) >= 0 ? "Inicio" : page
    function navigate(name) {
        search.clear()
        page = name
    }
    function openPlaylist(item) {
        selectedPlaylist = item
        navigate("Detalle playlist")
    }
    function playlistTracks(id) {
        let playlists = player.playlists
        return player.playlistTracks(id)
    }
    function playlistsWithCounts() {
        return player.playlists.map(function(p) {
            return Object.assign({}, p, {count: player.playlistTracks(p.id).length})
        })
    }
    function currentPlaylist() {
        return player.playlists.find(function(p) { return p.id === window.selectedPlaylist.id }) || window.selectedPlaylist
    }
    property string dialogAction: ""
    function editPlaylist(action) {
        dialogAction = action
        nameField.text = action === "rename" ? menuTarget.title : ""
        editDialog.open()
    }
    function libraryTracks() {
        let artist = trackList.artistFilter.trim().toLocaleLowerCase()
        let album = trackList.albumFilter.trim().toLocaleLowerCase()
        let result = player.tracks.filter(function(t) {
            return (t.artist || "").toLocaleLowerCase().includes(artist) &&
                   (t.album || "").toLocaleLowerCase().includes(album)
        })
        if (trackList.sortIndex === 1)
            result.sort(function(a,b) { return a.title.localeCompare(b.title) })
        else if (trackList.sortIndex === 2)
            result.sort(function(a,b) { return (a.length || 0) - (b.length || 0) })
        else result.reverse()
        return result
    }
    function searchResults() {
        let needle = query.toLocaleLowerCase()
        return player.tracks.filter(function(t) {
            return [t.title, t.artist, t.album].join(" ").toLocaleLowerCase().indexOf(needle) >= 0
        })
    }
    function showMenu(item, isPlaylist, x, y) {
        menuTarget = item
        menuIsPlaylist = isPlaylist
        let menuHeight = contextMenu.implicitHeight
        contextMenu.x = Math.max(8, Math.min(window.width - contextMenu.width - 8, x - contextMenu.width + 22))
        contextMenu.y = Math.max(8, Math.min(window.height - menuHeight - 8,
            y + menuHeight + 14 <= window.height - 8 ? y + 10 : y - menuHeight - 10))
        contextMenu.open()
    }
    Rectangle { anchors.fill: parent; color: "#080808" }
    Image {
        width: 95; height: parent.height
        anchors.left: parent.left
        source: "qrc:/ui/assets/edge.png"
        fillMode: Image.Stretch
        opacity: 0.35
    }
    Image {
        width: 95; height: parent.height
        anchors.right: parent.right
        source: "qrc:/ui/assets/edge.png"
        mirror: true
        fillMode: Image.Stretch
        opacity: 0.35
    }
    Rectangle {
        id: side
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: footer.top
        width: window.width < 1350 ? 200 : 232
        color: "#22080808"
        Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: "#242020" }
        Sidebar {
            anchors.fill: parent
            page: window.sidebarPage
            onNavigate: function(name) { window.navigate(name) }
        }
    }
    Item {
        id: header
        anchors.left: side.right
        anchors.right: parent.right
        anchors.top: parent.top
        height: window.height < 760 ? 72 : 84
        MouseArea {
            anchors.fill: parent
            onPressed: window.startSystemMove()
            onDoubleClicked: window.visibility === Window.Maximized ? window.showNormal() : window.showMaximized()
        }
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 22
            anchors.rightMargin: 14
            spacing: 14
            Rectangle {
                Layout.preferredWidth: Math.min(790, header.width * 0.64)
                Layout.maximumWidth: 790
                Layout.preferredHeight: 44
                radius: 23
                color: "#101010"
                border.color: search.activeFocus ? "#8d272d" : "#292727"
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 15
                    anchors.rightMargin: 10
                    spacing: 10
                    LouIcon { name: "search"; tone: "white"; width: 21; height: 21 }
                    LouField {
                        id: search
                        Layout.fillWidth: true
                        color: "#f2f2f2"
                        placeholderText: "Buscar canciones, artistas o álbumes..."
                        placeholderTextColor: "#929292"
                        font.pixelSize: 15
                        selectByMouse: true
                        background: Item {}
                        onAccepted: focus = false
                    }
                    IconButton {
                        visible: search.text.length > 0
                        icon: "close"; iconSize: 16; label: "Limpiar búsqueda"
                        implicitWidth: 26
                        onClicked: search.clear()
                    }
                }
            }
            Item { Layout.fillWidth: true }
            Row {
                spacing: 2
                IconButton { icon: "min"; iconSize: 16; label: "Minimizar"; onClicked: window.showMinimized() }
                IconButton { icon: "max"; iconSize: 16; label: "Maximizar"; onClicked: window.visibility === Window.Maximized ? window.showNormal() : window.showMaximized() }
                IconButton { icon: "close"; iconSize: 17; label: "Cerrar"; onClicked: window.close() }
            }
        }
    }
    Item {
        id: content
        anchors.left: side.right
        anchors.right: parent.right
        anchors.top: header.bottom
        anchors.bottom: footer.top
        anchors.leftMargin: 22
        anchors.rightMargin: 24
        anchors.topMargin: 8
        anchors.bottomMargin: 12
        HomePage {
            anchors.fill: parent
            visible: window.page === "Inicio" && !window.query
            onOpenPage: function(name) { window.navigate(name) }
            onOpenPlaylist: function(item) { window.openPlaylist(item) }
            onDeleteRequested: function(item) { window.confirmTrackDeletion(item) }
            onPlayItem: function(item, list) { player.playTrack(item, list) }
            onItemMenu: function(item, playlist, x, y) { window.showMenu(item, playlist, x, y) }
        }
        Flickable {
            anchors.fill: parent
            visible: window.page === "Playlists" && !window.query
            contentWidth: width
            contentHeight: playlistLayout.implicitHeight
            clip: true
            ColumnLayout {
                id: playlistLayout
                width: parent.width
                spacing: 16
                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        text: "Tus playlists"
                        color: "#f2f2f2"
                        font.pixelSize: 28
                        font.weight: Font.DemiBold
                        Layout.fillWidth: true
                    }
                    LouButton { text: "Crear playlist"; primary: true; onClicked: window.editPlaylist("create") }
                }
                CardShelf {
                    Layout.fillWidth: true
                    title: "Tus playlists"
                    showHeading: false
                    playlists: true
                    showAll: true
                    items: window.playlistsWithCounts()
                    showMore: false
                    onItemClicked: function(item) { window.openPlaylist(item) }
                    onItemMenu: function(item, x, y) { window.showMenu(item, true, x, y) }
                }
            }
        }
        TrackList {
            id: trackList
            anchors.fill: parent
            visible: !!window.query || !["Inicio", "Playlists", "Configuración"].includes(window.page)
            title: window.query ? "Resultados de búsqueda" :
                   window.page === "Detalle playlist" ? window.currentPlaylist().title : window.page
            description: window.query ? "Resultados para «" + window.query + "»" :
                         window.page === "Tu biblioteca" ? "Tu música local y la colección de muestra." :
                         window.page === "Detalle playlist" ? "Playlist local" :
                         window.page === "Más escuchadas" ? "Ordenadas por el historial de reproducciones local." :
                         window.page === "Cola" ? "Próximas canciones añadidas a la cola." : ""
            importAction: !window.query && window.page === "Tu biblioteca"
            items: window.query ? window.searchResults() :
                   window.page === "Detalle playlist" ? window.playlistTracks(window.selectedPlaylist.id) :
                   window.page === "Favoritos" ? player.tracks.filter(function(t) { return t.favorite }) :
                   window.page === "Recientes" ? player.recent :
                   window.page === "Recomendadas" ? player.recommended :
                   window.page === "Más escuchadas" ? player.popular :
                   window.page === "Cola" ? player.queue :
                   window.page === "Tu biblioteca" ? window.libraryTracks() : player.tracks
            onPlayItem: function(item, list) { player.playTrack(item, list) }
            onDeleteRequested: function(item) { window.confirmTrackDeletion(item) }
            playlistAction: !window.query && window.page === "Detalle playlist"
            playlistActive: player.activePlaylistId === window.selectedPlaylist.id
            playlistPlaying: playlistActive && player.playing
            onAddTracksRequested: trackPicker.open()
            onPlaylistPlaybackRequested: player.togglePlaylistPlayback(window.selectedPlaylist.id)
            onMenuItem: function(item, x, y) { window.showMenu(item, false, x, y) }
            onImportRequested: files.open()
            onFolderRequested: folders.open()
            onMediaRequested: mediaDialog.open()
        }
        Flickable {
            anchors.fill: parent
            visible: window.page === "Configuración" && !window.query
            contentWidth: width
            contentHeight: settingsLayout.implicitHeight + 20
            clip: true
            ColumnLayout {
            id: settingsLayout
            width: parent.width
            spacing: 18
            Text { text: "Configuración"; color: "#f2f2f2"; font.pixelSize: 28; font.weight: Font.DemiBold }
            Text { text: "Colección local"; color: "#f2f2f2"; font.pixelSize: 20 }
            Text { text: "Añade archivos de audio a tu biblioteca en este equipo."; color: "#929292"; font.pixelSize: 15 }
            LouButton { text: "Importar archivos"; onClicked: files.open() }
            Text { text: "Volumen"; color: "#f2f2f2"; font.pixelSize: 20 }
            LouSlider { Layout.preferredWidth: 260; from: 0; to: 1; value: player.volume; onMoved: player.volume = value }
            Text { text: "Dispositivo de salida"; color: "#f2f2f2"; font.pixelSize: 20 }
            LouCombo {
                model: player.audioDevices
                textRole: "name"
                currentIndex: player.outputDevice
                enabled: count > 0
                onActivated: function(index) { player.selectOutputDevice(index) }
            }
            Text { text: "Discord Rich Presence"; color: "#f2f2f2"; font.pixelSize: 20 }
            LouField {
                id: discordId
                Layout.preferredWidth: 300
                placeholderText: "Application ID de Discord"
                text: discord.applicationId
            }
            LouField {
                id: discordAsset
                Layout.preferredWidth: 300
                placeholderText: "Clave de imagen de Discord (opcional)"
                text: discord.assetKey
            }
            LouCheck { id: discordEnabled; text: "Mostrar mi actividad en Discord"; checked: discord.enabled }
            LouButton {
                text: "Guardar Discord"
                onClicked: discord.configure(discordId.text, discordEnabled.checked, discordAsset.text)
            }
            Text { text: discord.status; color: "#929292" }
            }
        }
    }
    PlayerBar {
        id: footer
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: window.height < 760 ? 88 : 104
        onShowQueue: window.navigate("Cola")
    }
    Dialogs.FileDialog {
        id: files
        title: "Importar archivos de audio"
        fileMode: Dialogs.FileDialog.OpenFiles
        nameFilters: ["Audio (*.mp3 *.flac *.wav *.ogg *.aac *.m4a)", "Todos los archivos (*)"]
        onAccepted: player.importFiles(selectedFiles)
    }
    Dialogs.FolderDialog {
        id: folders
        title: "Seleccionar carpeta musical"
        onAccepted: player.importFolder(selectedFolder)
    }
    LouDialog {
        id: mediaDialog
        width: Math.min(520, window.width - 32)
        height: Math.min(520, window.height - 32)
        modal: true
        anchors.centerIn: parent
        title: "Importar medio"
        property url destination: mediaImporter.defaultFolder
        contentItem: ScrollView {
            id: mediaScroll
            clip: true
            contentWidth: availableWidth
            contentHeight: mediaColumn.implicitHeight
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ScrollBar.vertical.policy: ScrollBar.AsNeeded
            ColumnLayout {
                id: mediaColumn
                width: mediaScroll.availableWidth
                spacing: 12
            LouButton {
                text: "Convertir archivo local"
                onClicked: { mediaDialog.close(); localConvertDialog.open() }
            }
            Text { text: "Enlace de Spotify, YouTube o archivo directo"; color: "#f2f2f2" }
            RowLayout {
                Layout.fillWidth: true
                LouField { id: mediaUrl; Layout.fillWidth: true; placeholderText: "Pega un enlace de Spotify o YouTube" }
                LouButton { text: "Guardar"; onClicked: mediaImporter.rememberLink(mediaUrl.text) }
            }
            RowLayout {
                visible: mediaImporter.links.length > 0
                Layout.fillWidth: true
                LouCombo { id: savedLinks; Layout.fillWidth: true; model: mediaImporter.links }
                LouButton { text: "Usar"; onClicked: mediaUrl.text = savedLinks.currentText }
                LouButton { text: "Quitar"; onClicked: mediaImporter.removeLink(savedLinks.currentText) }
            }
            LouButton {
                text: mediaDialog.destination.toString().length ? "Cambiar carpeta" : "Elegir carpeta de destino"
                onClicked: destinationFolder.open()
            }
            Text {
                text: mediaDialog.destination.toString()
                color: "#929292"
                elide: Text.ElideMiddle
                Layout.fillWidth: true
            }
            LouCombo { id: outputFormat; model: ["mp3", "m4a", "flac", "wav", "ogg", "aac", "mp4", "webm", "original"] }
            Text {
                text: "Spotify busca una versión coincidente en YouTube."
                color: "#929292"; font.pixelSize: 11
            }
            LouCheck { id: authorized; text: "Confirmo la descarga" }
            ProgressBar { Layout.fillWidth: true; visible: mediaImporter.busy; value: mediaImporter.progress }
            Text {
                text: mediaImporter.status
                color: "#b7b7b7"
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
            }
        }
        footer: Rectangle {
            implicitHeight: 58
            color: "#111111"
            RowLayout {
                anchors.fill: parent
                anchors.margins: 8
                LouButton {
                    text: "Descargar"
                    enabled: !mediaImporter.busy && authorized.checked && mediaDialog.destination.toString().length > 0
                    onClicked: mediaImporter.start(mediaUrl.text, mediaDialog.destination, outputFormat.currentText, authorized.checked)
                }
                LouButton { text: "Cancelar"; enabled: mediaImporter.busy; onClicked: mediaImporter.cancel() }
                Item { Layout.fillWidth: true }
                LouButton { text: "Cerrar"; onClicked: mediaDialog.close() }
            }
        }
    }
    LouDialog {
        id: localConvertDialog
        width: Math.min(520, window.width - 32)
        height: Math.min(500, window.height - 32)
        modal: true
        anchors.centerIn: parent
        title: "Convertir archivo local"
        property url sourceFile
        property url destination: mediaImporter.defaultFolder
        contentItem: ScrollView {
            id: conversionScroll
            clip: true
            contentWidth: availableWidth
            contentHeight: conversionColumn.implicitHeight
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ScrollBar.vertical.policy: ScrollBar.AsNeeded
            ColumnLayout {
                id: conversionColumn
                width: conversionScroll.availableWidth
                spacing: 12
            LouButton { text: "Elegir vídeo o audio local"; onClicked: localSourceDialog.open() }
            Text {
                text: localConvertDialog.sourceFile.toString()
                color: "#929292"; elide: Text.ElideMiddle; Layout.fillWidth: true
            }
            LouButton { text: "Elegir carpeta de destino"; onClicked: localDestinationDialog.open() }
            Text {
                text: localConvertDialog.destination.toString()
                color: "#929292"; elide: Text.ElideMiddle; Layout.fillWidth: true
            }
            RowLayout {
                Text { text: "Formato de salida"; color: "#f2f2f2" }
                LouCombo {
                    id: localFormat
                    model: ["m4a", "mp3", "flac", "wav", "ogg", "aac", "mp4", "webm"]
                }
            }
            LouCheck { id: localAuthorized; text: "Tengo autorización para convertir este archivo" }
            ProgressBar { visible: mediaImporter.busy; indeterminate: mediaImporter.busy; Layout.fillWidth: true }
            Text { text: mediaImporter.status; color: "#b7b7b7"; wrapMode: Text.Wrap; Layout.fillWidth: true }
            }
        }
        footer: Rectangle {
            implicitHeight: 58
            color: "#111111"
            RowLayout {
                anchors.fill: parent
                anchors.margins: 8
                LouButton {
                    text: "Convertir"
                    enabled: !mediaImporter.busy && localAuthorized.checked &&
                             localConvertDialog.sourceFile.toString().length > 0 &&
                             localConvertDialog.destination.toString().length > 0
                    onClicked: mediaImporter.convertLocal(localConvertDialog.sourceFile,
                        localConvertDialog.destination, localFormat.currentText, localAuthorized.checked)
                }
                LouButton { text: "Cancelar"; enabled: mediaImporter.busy; onClicked: mediaImporter.cancel() }
                Item { Layout.fillWidth: true }
                LouButton { text: "Cerrar"; onClicked: localConvertDialog.close() }
            }
        }
    }
    Dialogs.FileDialog {
        id: localSourceDialog
        title: "Seleccionar archivo multimedia"
        nameFilters: ["Multimedia (*.mp4 *.webm *.mkv *.mov *.avi *.mp3 *.m4a *.wav *.flac *.ogg *.aac)", "Todos los archivos (*)"]
        onAccepted: localConvertDialog.sourceFile = selectedFile
    }
    Dialogs.FolderDialog {
        id: localDestinationDialog
        title: "Carpeta para el archivo convertido"
        onAccepted: localConvertDialog.destination = selectedFolder
    }
    Dialogs.FolderDialog {
        id: destinationFolder
        title: "Destino del medio"
        onAccepted: mediaDialog.destination = selectedFolder
    }
    LouDialog {
        id: deleteTrackDialog
        width: Math.min(440, window.width - 32)
        height: 200
        modal: true
        anchors.centerIn: parent
        title: "Eliminar canción"
        confirmText: "Eliminar"
        cancelText: "Cancelar"
        contentItem: Text {
            color: "#f2f2f2"
            wrapMode: Text.WordWrap
            text: window.deleteTarget.demo
                ? "¿Eliminar «" + (window.deleteTarget.title || "") + "» de la biblioteca de muestras?"
                : "¿Eliminar «" + (window.deleteTarget.title || "") + "»? El archivo local se moverá a la papelera y se quitará de todas las playlists."
        }
        onAccepted: player.deleteTrackFromDevice(window.deleteTarget.id)
    }
    LouDialog {
        id: editDialog
        width: 380
        height: 170
        modal: true
        anchors.centerIn: parent
        title: window.dialogAction === "create" ? "Crear playlist" :
               window.dialogAction === "rename" ? "Renombrar playlist" : "Eliminar playlist"
        confirmText: window.dialogAction === "delete" ? "Eliminar" : "Guardar"
        cancelText: "Cancelar"
        contentItem: ColumnLayout {
            Text {
                visible: window.dialogAction === "delete"
                text: "¿Eliminar la playlist «" + (window.menuTarget.title || "") + "»?"
                color: "#f2f2f2"
            }
            LouField {
                id: nameField
                Layout.fillWidth: true
                visible: window.dialogAction !== "delete"
                placeholderText: "Nombre de la playlist"
                onAccepted: editDialog.accept()
            }
        }
        onAccepted: {
            if (window.dialogAction === "create") player.createPlaylist(nameField.text)
            else if (window.dialogAction === "rename") {
                player.renamePlaylist(window.menuTarget.id, nameField.text)
            } else if (window.dialogAction === "delete") {
                player.deletePlaylist(window.menuTarget.id)
                if (window.page === "Detalle playlist") window.navigate("Playlists")
            }
        }
    }
    LouDialog {
        id: addDialog
        width: 380
        height: Math.min(460, 140 + player.playlists.length * 44)
        modal: true
        anchors.centerIn: parent
        title: "Añadir a playlist"
        confirmText: "Cerrar"
        contentItem: ListView {
            clip: true
            spacing: 5
            model: player.playlists
            delegate: LouButton {
                required property var modelData
                width: ListView.view.width
                text: modelData.title
                onClicked: {
                    player.addToPlaylist(modelData.id, window.menuTarget.id)
                    addDialog.close()
                }
            }
        }
    }
    LouDialog {
        id: trackPicker
        width: Math.min(560, window.width - 32)
        height: Math.min(540, window.height - 32)
        modal: true
        anchors.centerIn: parent
        title: "Añadir música a la playlist"
        property var selectedIds: []
        property var existingIds: {
            let playlists = player.playlists
            return player.playlistTracks(window.selectedPlaylist.id || "").map(function(t) { return t.id })
        }
        onOpened: { selectedIds = []; pickerSearch.clear() }
        contentItem: ColumnLayout {
            spacing: 10
            LouField {
                id: pickerSearch
                Layout.fillWidth: true
                placeholderText: "Buscar canción, artista o álbum..."
            }
            ListView {
                id: pickerList
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 3
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                model: {
                    let needle = pickerSearch.text.trim().toLocaleLowerCase()
                    return player.tracks.filter(function(t) {
                        return [t.title, t.artist, t.album].join(" ").toLocaleLowerCase().includes(needle)
                    })
                }
                delegate: CheckDelegate {
                    required property var modelData
                    width: pickerList.width
                    text: modelData.title + " · " + modelData.artist + (modelData.demo ? " · Muestra" : "")
                    enabled: !trackPicker.existingIds.includes(modelData.id)
                    checked: trackPicker.existingIds.includes(modelData.id) || trackPicker.selectedIds.includes(modelData.id)
                    onToggled: {
                        let ids = trackPicker.selectedIds.slice()
                        if (checked && !ids.includes(modelData.id)) ids.push(modelData.id)
                        else if (!checked) ids = ids.filter(function(id) { return id !== modelData.id })
                        trackPicker.selectedIds = ids
                    }
                }
            }
        }
        footer: Rectangle {
            implicitHeight: 58
            color: "#111111"
            RowLayout {
                anchors.fill: parent
                anchors.margins: 8
                Text {
                    text: trackPicker.selectedIds.length + " seleccionadas"
                    color: "#a5a5a5"
                    Layout.fillWidth: true
                }
                LouButton { text: "Cancelar"; onClicked: trackPicker.close() }
                LouButton {
                    text: "Añadir"
                    enabled: trackPicker.selectedIds.length > 0
                    onClicked: {
                        for (const id of trackPicker.selectedIds)
                            player.addToPlaylist(window.selectedPlaylist.id, id)
                        trackPicker.close()
                    }
                }
            }
        }
    }
    Menu {
        id: contextMenu
        width: 234
        padding: 6
        background: Rectangle {
            color: "#101010"
            radius: 10
            border.color: "#411515"
            border.width: 1
        }
        transformOrigin: Popup.TopRight
        enter: Transition {
            ParallelAnimation {
                NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 130 }
                NumberAnimation { property: "scale"; from: 0.96; to: 1; duration: 160; easing.type: Easing.OutCubic }
            }
        }
        exit: Transition {
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 90 }
        }
        LouMenuItem {
            text: window.menuIsPlaylist ? "Abrir playlist" : "Reproducir"
            onTriggered: {
                if (window.menuIsPlaylist) window.openPlaylist(window.menuTarget)
                else player.playTrack(window.menuTarget, player.tracks)
            }
        }
        LouMenuItem {
            visible: window.menuIsPlaylist
            height: visible ? implicitHeight : 0
            text: "Renombrar"
            onTriggered: window.editPlaylist("rename")
        }
        LouMenuItem {
            visible: window.menuIsPlaylist
            height: visible ? implicitHeight : 0
            text: window.menuTarget.favorite ? "Quitar playlist favorita" : "Marcar playlist favorita"
            onTriggered: player.favoritePlaylist(window.menuTarget.id)
        }
        LouMenuItem {
            visible: window.menuIsPlaylist
            height: visible ? implicitHeight : 0
            text: "Eliminar playlist"
            onTriggered: window.editPlaylist("delete")
        }
        LouMenuItem {
            visible: !window.menuIsPlaylist
            height: visible ? implicitHeight : 0
            text: "Añadir a playlist"
            onTriggered: addDialog.open()
        }
        LouMenuItem {
            visible: !window.menuIsPlaylist && window.page === "Detalle playlist" && !window.query
            height: visible ? implicitHeight : 0
            text: "Subir en playlist"
            onTriggered: player.moveInPlaylist(window.selectedPlaylist.id, window.menuTarget.id, -1)
        }
        LouMenuItem {
            visible: !window.menuIsPlaylist && window.page === "Detalle playlist" && !window.query
            height: visible ? implicitHeight : 0
            text: "Bajar en playlist"
            onTriggered: player.moveInPlaylist(window.selectedPlaylist.id, window.menuTarget.id, 1)
        }
        LouMenuItem {
            visible: !window.menuIsPlaylist && window.page === "Detalle playlist" && !window.query
            height: visible ? implicitHeight : 0
            text: "Quitar de playlist"
            onTriggered: player.removeFromPlaylist(window.selectedPlaylist.id, window.menuTarget.id)
        }
        LouMenuItem {
            visible: !window.menuIsPlaylist
            height: visible ? implicitHeight : 0
            text: window.menuTarget.favorite ? "Quitar de favoritos" : "Añadir a favoritos"
            onTriggered: player.toggleFavorite(window.menuTarget.id)
        }
        LouMenuItem {
            visible: !window.menuIsPlaylist
            height: visible ? implicitHeight : 0
            text: "Añadir a la cola"
            onTriggered: player.enqueue(window.menuTarget)
        }
        LouMenuItem {
            visible: !window.menuIsPlaylist
            height: visible ? implicitHeight : 0
            text: "Eliminar del dispositivo"
            onTriggered: window.confirmTrackDeletion(window.menuTarget)
        }
    }
    Rectangle {
        id: toast
        z: 50
        visible: false
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: footer.top
        anchors.bottomMargin: 16
        width: Math.min(window.width - 40, toastText.implicitWidth + 36)
        height: toastText.implicitHeight + 24
        color: "#261919"
        border.color: "#693232"
        radius: 9
        Text {
            id: toastText
            anchors.centerIn: parent
            width: parent.width - 28
            wrapMode: Text.Wrap
            color: "#f2f2f2"
            font.pixelSize: 14
        }
        Timer { id: toastTimer; interval: 4500; onTriggered: toast.visible = false }
    }
    Connections {
        target: player
        function onNotice(message) {
            toastText.text = message
            toast.visible = true
            toastTimer.restart()
        }
    }
    Repeater {
        model: [
            {edge: Qt.LeftEdge, x: 0, y: 6, w: 5, h: window.height - 12, cursor: Qt.SizeHorCursor},
            {edge: Qt.RightEdge, x: window.width - 5, y: 6, w: 5, h: window.height - 12, cursor: Qt.SizeHorCursor},
            {edge: Qt.TopEdge, x: 6, y: 0, w: window.width - 12, h: 5, cursor: Qt.SizeVerCursor},
            {edge: Qt.BottomEdge, x: 6, y: window.height - 5, w: window.width - 12, h: 5, cursor: Qt.SizeVerCursor},
            {edge: Qt.LeftEdge | Qt.TopEdge, x: 0, y: 0, w: 6, h: 6, cursor: Qt.SizeFDiagCursor},
            {edge: Qt.RightEdge | Qt.TopEdge, x: window.width - 6, y: 0, w: 6, h: 6, cursor: Qt.SizeBDiagCursor},
            {edge: Qt.LeftEdge | Qt.BottomEdge, x: 0, y: window.height - 6, w: 6, h: 6, cursor: Qt.SizeBDiagCursor},
            {edge: Qt.RightEdge | Qt.BottomEdge, x: window.width - 6, y: window.height - 6, w: 6, h: 6, cursor: Qt.SizeFDiagCursor}
        ]
        MouseArea {
            required property var modelData
            z: 100
            visible: window.visibility !== Window.Maximized
            x: modelData.x; y: modelData.y
            width: modelData.w; height: modelData.h
            cursorShape: modelData.cursor
            onPressed: window.startSystemResize(modelData.edge)
        }
    }
}
