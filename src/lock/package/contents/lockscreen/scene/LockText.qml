pragma Singleton
import QtQuick

QtObject {
    // Written by the scene.
    property bool hours24: true

    // "09:41", or "9:41 AM".
    function time(date: date): string {
        return date.toLocaleTimeString(Qt.locale("C"), hours24 ? "HH:mm" : "h:mm AP")
    }

    function longDate(date: date): string {
        const text = date.toLocaleDateString(Qt.locale("pt_BR"), "dddd, d 'de' MMMM")
        return text.charAt(0).toUpperCase() + text.slice(1)
    }

    function greeting(date: date, fullName: string): string {
        const hour = date.getHours()
        const words = hour < 5 || hour >= 18 ? qsTr("Good evening") : hour < 12 ? qsTr("Good morning") : qsTr("Good afternoon")
        const name = fullName.trim().split(/\s+/)[0]
        return name ? words + ", " + name : words
    }
}
