import QtQuick
import QtQuick.Layouts
Item {
    id: root
    property string title
    property var items: []
    property bool playlists: false
    property int maxCards: playlists ? 5 : 6
    property bool showMore: true
    property bool showHeading: true
    property bool showAll: false
    signal moreClicked()
    signal itemClicked(var item)
    signal itemMenu(var item, real x, real y)
    signal deleteRequested(var item)
    implicitHeight: layout.implicitHeight
    ColumnLayout {
        id: layout
        width: parent.width
        spacing: 16
        SectionHeading {
            visible: root.showHeading
            title: root.title
            showMore: root.showMore
            Layout.fillWidth: true
            onMoreClicked: root.moreClicked()
        }
        GridLayout {
            id: grid
            Layout.fillWidth: true
            columns: Math.max(1, Math.min(root.maxCards, Math.floor((root.width + 16) / 165)))
            columnSpacing: 16
            rowSpacing: 16
            readonly property real cardWidth: Math.max(1, Math.min(220, Math.floor((root.width - (columns - 1) * columnSpacing) / columns)))
            Repeater {
                model: root.showAll ? root.items : root.items.slice(0, grid.columns)
                MusicCard {
                    required property var modelData
                    Layout.fillWidth: false
                    Layout.preferredWidth: grid.cardWidth
                    Layout.minimumWidth: grid.cardWidth
                    Layout.maximumWidth: grid.cardWidth
                    dataItem: modelData
                    playlist: root.playlists
                    subtitle: root.playlists ? modelData.count + " canciones" : modelData.artist
                    onActivated: root.itemClicked(modelData)
                    onMenuRequested: function(x, y) { root.itemMenu(modelData, x, y) }
                    onDeleteRequested: root.deleteRequested(modelData)
                }
            }
        }
    }
}
