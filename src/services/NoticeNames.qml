pragma Singleton
import QtQml

// How the interface writes about the notices: O.ago of design/orla-core.js and design/Avisos.dc.html.
QtObject {
    function ago(at, now) {
        const minutes = Math.floor((now - at) / 60000)
        if (minutes < 1) {
            return qsTr("now")
        }
        if (minutes < 60) {
            return qsTr("%1 min ago").arg(minutes)
        }
        const hours = Math.floor(minutes / 60)
        if (hours < 24) {
            return qsTr("%1 h ago").arg(hours)
        }
        const days = Math.floor(hours / 24)
        return days === 1 ? qsTr("yesterday") : qsTr("%1 days ago").arg(days)
    }
    function fresh(count) {
        return count > 0 ? qsTr("%n new notice(s)", "", count) : qsTr("Notices")
    }
    function unread(count) {
        return qsTr("%n unread notice(s)", "", count)
    }
    // For a screen reader, all at once.
    function spoken(notice) {
        return [notice.name, notice.title, notice.body].filter((text, place, all) => text !== "" && all.indexOf(text) === place).join(". ")
    }
}
