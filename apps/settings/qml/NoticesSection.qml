import Orla.Services

Section {
    readonly property string away: Programs.inOrla ? "" : qsTr("Only inside of an Orla session")
    // Those that sent something: a program is known by its desktop entry, or by "name:NAME" when it has none.
    readonly property var senders: NoticePreferences.known.map(id => {
        const program = Programs.list.find(one => one.application === id)
        return { id: id, name: program?.name ?? (id.startsWith("name:") ? id.slice(5) : id.replace(/\.desktop$/, "")),
            // As its notices, when it has none.
            icon: program?.icon ?? "notices", ownIcon: program?.ownIcon ?? true }
    }).sort((one, other) => one.name.localeCompare(other.name))

    name: "notif"
    title: qsTr("Notices")
    note: qsTr("Who can send them, and when")
    symbol: "bell"
    groups: [
        {
            title: "",
            rows: [
                toggle(qsTr("Do not disturb"), qsTr("Notices arrive in silence and stay in the list"), NoticePreferences.quiet,
                    on => NoticePreferences.quiet = on),
                Object.assign(button(qsTr("See how it looks"), "", qsTr("Send a test"), () => NoticeTest.send(qsTr("Test notice"),
                    NoticePreferences.quiet ? qsTr("It arrived in silence.") : qsTr("This is how notices arrive."))), { reason: away })
            ]
        },
        {
            title: qsTr("By application"),
            isLong: true,
            rows: senders.length === 0 ? [fact(qsTr("No application sent a notice yet"), qsTr("Each one appears here after its first notice"), "")]
                : senders.map(sender => Object.assign(
                    toggle(sender.name, NoticePreferences.muted.includes(sender.id) ? qsTr("In silence") : qsTr("Shows notices"),
                        !NoticePreferences.muted.includes(sender.id), on => NoticePreferences.setMuted(sender.id, !on)),
                    { icon: sender.icon, ownIcon: sender.ownIcon }))
        }
    ]
}
