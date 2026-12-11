import QtQuick

// Not drawn. QtObject and not Item, so that it takes no space in layouts.
QtObject {
    property var coordinate
    property point anchorPoint
    property Item sourceItem
    property real zoomLevel: 0
    property real z: 0
    property bool visible: true
}
