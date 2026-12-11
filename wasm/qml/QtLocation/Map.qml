import QtQuick
import QtQuick.Controls

// No map tiles in the browser build yet. Keeps the interface of the Map that
// VESC Tool uses, so that the rest of the page works.
Item {
    id: root
    property var plugin
    property var center
    property real zoomLevel: 13
    property real minimumZoomLevel: 0
    property real maximumZoomLevel: 20
    property real bearing: 0
    property var supportedMapTypes: []
    property var activeMapType

    function addMapItem(item) {}
    function removeMapItem(item) {}
    function clearMapItems() {}
    function fitViewportToGeoShape(shape, margins) {}
    function toCoordinate(position, clipToViewPort) { return center }
    function pan(dx, dy) {}
    function alignCoordinateToPoint(coordinate, point) {}

    Rectangle {
        anchors.fill: parent
        color: "#1e1e1e"
        z: -1

        Label {
            anchors.centerIn: parent
            width: parent.width - 20
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: qsTr("The map is not available in the browser version yet.")
            opacity: 0.6
        }
    }
}
