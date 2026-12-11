import QtQuick

// Not drawn. QtObject and not Item, so that it takes no space in layouts.
QtObject {
    property var path: []
    property bool visible: true
    property QtObject line: QtObject {
        property real width: 1
        property color color: "black"
    }

    function addCoordinate(coordinate) {
        var p = path
        p.push(coordinate)
        path = p
    }
}
