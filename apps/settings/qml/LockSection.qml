import Orla.Services
import Orla.Settings

Section {
    id: root

    // The window for development has no lock.
    readonly property string away: ScreenLock.available ? "" : qsTr("This session has no lock screen")
    readonly property var times: [[0, qsTr("Never")], ...[1, 5, 15, 30].map(minutes => [minutes, qsTr("%n minute(s)", "", minutes)])]

    name: "lock"
    title: qsTr("Lock screen")
    note: qsTr("What appears before the password")
    symbol: "lock"
    head: LockHead {}
    groups: [
        {
            title: qsTr("Background"),
            rows: [
                list(qsTr("Wallpaper"), "", [["", qsTr("The one of the desktop")], ...Wallpapers.ids.map(id => [id, Wallpapers.names[id]])],
                    LockPreferences.wallpaper, wallpaper => LockPreferences.wallpaper = wallpaper),
                range(qsTr("Blur"), "", LockPreferences.blur, 0, 30, " px", blur => LockPreferences.blur = blur),
                Object.assign(button(qsTr("See how it looks"), "", qsTr("Lock now"), () => ScreenLock.lock()), { reason: away })
            ]
        },
        {
            title: qsTr("What to show"),
            rows: [
                choice(qsTr("Notices"), LockPreferences.notices === "app" ? qsTr("Shows only the application, without the content")
                    : LockPreferences.notices === "none" ? qsTr("Nobody sees anything before you enter") : qsTr("Shows the title and the content"),
                    [["all", qsTr("Complete")], ["app", qsTr("Only the application")], ["none", qsTr("None")]],
                    LockPreferences.notices, notices => LockPreferences.notices = notices),
                toggle(qsTr("Next event"), qsTr("Of the calendar"), LockPreferences.agenda, on => LockPreferences.agenda = on),
                toggle(qsTr("Music controls"), qsTr("While something plays"), LockPreferences.media, on => LockPreferences.media = on)
            ]
        },
        {
            title: qsTr("When to lock"),
            rows: [
                fact(qsTr("When it comes back from sleep"), qsTr("Protects the computer that is closed or carried"), qsTr("Always")),
                list(qsTr("When nobody uses it"), qsTr("Waits for a video to end"), times, LockPreferences.minutes,
                    minutes => LockPreferences.minutes = minutes, qsTr("%n minute(s)", "", LockPreferences.minutes))
            ]
        }
    ]
}
