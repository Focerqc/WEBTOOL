pragma Singleton
import QtQml

// The coordinate functions of QtPositioning that VESC Tool uses
QtObject {
    function coordinate(latitude, longitude, altitude) {
        var lat = (latitude === undefined) ? NaN : Number(latitude)
        var lon = (longitude === undefined) ? NaN : Number(longitude)
        var c = {
            latitude: lat,
            longitude: lon,
            altitude: (altitude === undefined) ? NaN : Number(altitude),
            isValid: isFinite(lat) && isFinite(lon) &&
                     lat >= -90 && lat <= 90 && lon >= -180 && lon <= 180
        }
        var rad = Math.PI / 180
        // Meters on a sphere, as QGeoCoordinate::distanceTo
        c.distanceTo = function(o) {
            var dLat = (o.latitude - c.latitude) * rad
            var dLon = (o.longitude - c.longitude) * rad
            var h = Math.sin(dLat / 2) * Math.sin(dLat / 2) +
                    Math.cos(c.latitude * rad) * Math.cos(o.latitude * rad) *
                    Math.sin(dLon / 2) * Math.sin(dLon / 2)
            return 2 * 6371007.2 * Math.atan2(Math.sqrt(h), Math.sqrt(1 - h))
        }
        // Degrees from north, as QGeoCoordinate::azimuthTo
        c.azimuthTo = function(o) {
            var dLon = (o.longitude - c.longitude) * rad
            var y = Math.sin(dLon) * Math.cos(o.latitude * rad)
            var x = Math.cos(c.latitude * rad) * Math.sin(o.latitude * rad) -
                    Math.sin(c.latitude * rad) * Math.cos(o.latitude * rad) * Math.cos(dLon)
            return (Math.atan2(y, x) / rad + 360) % 360
        }
        return c
    }

    function rectangle(coordinates) {
        return { coordinates: coordinates, isValid: coordinates && coordinates.length > 0 }
    }
}
