import Orla.Files
import Orla.Services

Section {
    id: root

    readonly property var kinds: ({
        screenshot: { title: qsTr("Pictures of the screen"), allowed: qsTr("Takes them without asking"), refused: qsTr("Cannot take them") },
        camera: { title: qsTr("Camera"), allowed: qsTr("Uses it without asking"), refused: qsTr("Cannot use it") },
        location: { title: qsTr("Location"), allowed: qsTr("Knows it without asking"), refused: qsTr("Cannot know it") },
        notifications: { title: qsTr("Notices"), allowed: qsTr("Sends them"), refused: qsTr("Cannot send them") },
        inhibit: { title: qsTr("Keep the screen on"), allowed: qsTr("Allowed"), refused: qsTr("Not allowed") },
        gamemode: { title: qsTr("Game mode"), allowed: qsTr("Allowed"), refused: qsTr("Not allowed") }
    })
    readonly property var stored: AppPermissions.all.map(one => one.kind).filter((kind, i, all) => all.indexOf(kind) === i)

    function permissionRow(one) {
        const program = Programs.list.find(program => program.application === one.application + ".desktop")
        const name = one.application === "" ? qsTr("Unidentified applications") : program?.name ?? one.application
        return Object.assign(button(name, one.allowed ? kinds[one.kind].allowed : kinds[one.kind].refused, qsTr("Withdraw"),
            () => AppPermissions.withdraw(one.kind, one.application)),
            { icon: program?.icon ?? (one.application || "application-x-executable"), ownIcon: program?.ownIcon ?? false })
    }

    name: "priv"
    title: qsTr("Files and privacy")
    note: qsTr("What the system remembers")
    symbol: "lock"
    onOpened: AppPermissions.watching = true
    groups: [
        {
            title: qsTr("Files"),
            rows: [
                toggle(qsTr("Open with one click"), qsTr("In place of a double click"), FilePreferences.oneClick, on => FilePreferences.oneClick = on),
                toggle(qsTr("Show what changed a short time ago"), qsTr("In the first page of the files"), FilePreferences.recents,
                    on => FilePreferences.recents = on),
                choice(qsTr("Show files in"), "", [["grid", qsTr("Grid")], ["list", qsTr("List")]], FilePreferences.view, view => FilePreferences.view = view),
                toggle(qsTr("Information panel"), qsTr("Beside the list of files"), FilePreferences.info, on => FilePreferences.info = on)
            ]
        },
        {
            title: qsTr("Clear"),
            rows: [
                row(qsTr("Stored notices"), !NoticeBook.available ? qsTr("Only inside of an Orla session")
                    : NoticeBook.count === 0 ? qsTr("None") : qsTr("%n notice(s)", "", NoticeBook.count),
                    ...(NoticeBook.count > 0 ? [{ kind: "button", value: qsTr("Clear"), run: () => NoticeBook.clear() }] : []))
            ]
        },
        ...(stored.length > 0 ? stored.map(kind => ({
            title: kinds[kind].title,
            isLong: true,
            rows: AppPermissions.all.filter(one => one.kind === kind).map(one => permissionRow(one))
        })) : [{
            title: qsTr("What applications can do"),
            rows: !AppPermissions.watching ? [] : [
                AppPermissions.available
                    ? fact(qsTr("No application has a permission stored"), qsTr("Each answer that is remembered appears here"), "")
                    : fact(qsTr("The permissions cannot be read"), qsTr("The service of the portals is not in this session"), "")
            ]
        }]),
        {
            title: qsTr("Good to know"),
            rows: [
                fact(qsTr("Sharing the screen is always asked"), qsTr("It is not remembered, and a mark stays on the screen until it ends"), ""),
                fact(qsTr("Only sandboxed applications are limited"), qsTr("The others, such as those of the system packages, reach the files and the screen of your account without asking"), "")
            ]
        }
    ]
}
