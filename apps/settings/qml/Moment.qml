pragma Singleton
import QtQml
import Orla.Settings

// The time and the date, as the page about them writes them.
QtObject {
    id: root

    property Clock clock: Clock {
        hours24: Desktop.hours24
        seconds: true
    }
    readonly property string time: clock.time
    readonly property string date: clock.fullDate
    readonly property string zone: clock.zone
}
