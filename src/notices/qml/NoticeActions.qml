pragma Singleton
import QtQml
import Orla.Services

// The menu of a notice in design/Avisos.dc.html, for the shell and for the application.
QtObject {
    function menu(notice, source: NoticeSource, open) {
        const muted = NoticePreferences.isMuted(notice.sender)
        return [
            { label: qsTr("Open"), symbol: "open", run: open },
            { label: notice.read ? qsTr("Mark as not read") : qsTr("Mark as read"), symbol: "check",
                run: () => source.setRead(notice.id, !notice.read) },
            // What Orla itself has to say is not a sender that can be silenced.
            ...(notice.sender === "orla" ? [] : [{ label: muted ? qsTr("Show the notices of %1").arg(notice.name) : qsTr("Silence %1").arg(notice.name),
                symbol: muted ? "bell" : "bellOff", run: () => NoticePreferences.setMuted(notice.sender, !muted) }]),
            { separator: true },
            { label: qsTr("Remove"), symbol: "trash", danger: true, run: () => source.remove(notice.id) }
        ]
    }
}
