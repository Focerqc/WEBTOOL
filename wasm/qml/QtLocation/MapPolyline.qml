import QtQml

// Not drawn. QtObject and not Item, so that it takes no space in layouts.
QtObject {
    property var path: []
    property bool visible: true
    readonly property MapLine line: MapLine {}

    function addCoordinate(coordinate) {
        var p = path
        p.push(coordinate)
        path = p
    }
}
