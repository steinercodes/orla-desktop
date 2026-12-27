import QtQml
import Orla
import Orla.Calendar
import Orla.Services
import Orla.Settings
import Orla.Shell

// What the lock screen shows of the session, and what a person may do from there: design/Bloqueio.dc.html. What the
// person hides, or this computer does not have, is not in it at all.
QtObject {
    id: root

    // The person turned to this notice, and proved who they are.
    signal noticeOpened(var notice)

    property date now: new Date()
    // The answer to a request that the computer did not accept.
    property var trouble: null
    property int troubles: 0
    property string waiting: "" // The id of a notice.
    property bool looking: false
    readonly property int mostNotices: 4
    readonly property var powerNames: ({ suspend: PowerActions.Suspend, restart: PowerActions.Restart, turnOff: PowerActions.TurnOff })

    // Some are not for this screen, whatever the person chose.
    readonly property var told: LockPreferences.notices === "none" || Notices.unread === 0 ? []
        : Notices.latest(Notices.count).filter(notice => notice.lock !== "nothing")
    readonly property var notices: told.slice(0, mostNotices).map(notice => card(notice))
    readonly property var next: {
        const [first] = LockPreferences.agenda && Agenda.today !== "" ? Agenda.upcoming(1) : []
        return first ? { title: first.title, when: Agenda.when(first) } : null
    }
    readonly property var media: LockPreferences.media && Media.available
        ? { title: Media.title, by: Media.by, playing: Media.playing, previous: Media.canGoPrevious, next: Media.canGoNext } : null
    readonly property var indicators: [
        ...(NetworkNames.stateSymbol !== "" ? [{ symbol: NetworkNames.stateSymbol, text: "", name: NetworkNames.state }] : []),
        ...(Bluetooth.enabled ? [{ symbol: "bt", text: "", name: qsTr("Bluetooth is on") }] : []),
        ...(Battery.present ? [{ symbol: "", text: qsTr("%1%").arg(Battery.percent), name: PowerNames.battery }] : [])
    ]
    readonly property var actions: [
        ...(PowerActions.canSuspend ? ["suspend"] : []),
        ...(PowerActions.canRestart ? ["restart"] : []),
        ...(PowerActions.canTurnOff ? ["turnOff"] : [])
    ]

    property LockPlace place: LockPlace {
        content: ScreenLock.locked ? {
            notices: root.notices, unread: root.told.length,
            next: root.next, media: root.media, indicators: root.indicators, actions: root.actions,
            hasWindows: Shell.hasWindows, trouble: root.trouble
        } : ({})
        onActed: action => root.act(action)
    }
    // Each minute, and also right after the computer slept.
    property Clock clock: Clock {}
    property Connections minute: Connections {
        target: root.clock
        enabled: ScreenLock.locked
        function onChanged() { root.now = new Date() }
    }
    property Connections lock: Connections {
        target: ScreenLock
        function onLockedChanged() {
            root.now = new Date()
            root.trouble = null
            if (!ScreenLock.locked) {
                Sound.play("enter")
            }
            const notice = root.waiting
            root.waiting = ""
            if (!ScreenLock.locked && notice !== "") {
                const found = Notices.named(notice)
                if (found.id !== "") {
                    root.noticeOpened(found)
                }
            }
        }
    }
    property Connections power: Connections {
        target: PowerActions
        function onBlocksFound(action, blocks) {
            if (!root.looking) {
                return
            }
            root.looking = false
            if (blocks.length > 0) {
                root.tell(action, blocks.map(block => qsTr("%1: %2").arg(block.who).arg(block.why)).join(". "))
            } else if (ScreenLock.locked) {
                PowerActions.run(action)
            }
        }
        function onRefused(action) {
            if (ScreenLock.locked) {
                root.looking = false
                root.tell(action, "")
            }
        }
    }

    function card(notice) {
        const sender = Shell.application(notice.application)
        const whole = LockPreferences.notices === "all" && notice.lock === ""
        // Never the picture that came with it, which may show what the person hides.
        return Object.assign({
            id: notice.id,
            title: whole && notice.title !== "" ? notice.title : notice.name !== "" ? notice.name : qsTr("Orla"),
            body: whole ? notice.body : qsTr("New notice"),
            moment: NoticeNames.ago(notice.at, now)
        }, sender.id === "" || sender.ownIcon ? { own: sender.ownIcon ? sender.icon : "notices" } : { icon: sender.icon })
    }
    function tell(action, text) {
        trouble = {
            number: ++troubles, text: text,
            title: action === PowerActions.Restart ? qsTr("The computer cannot restart now")
                : action === PowerActions.TurnOff ? qsTr("The computer cannot be turned off now") : qsTr("The computer cannot be suspended now")
        }
    }
    function act(action) {
        if (action === "refused") {
            Sound.play("refused")
            return
        }
        trouble = null
        const colon = action.indexOf(":")
        const name = colon < 0 ? action : action.slice(0, colon), thing = colon < 0 ? "" : action.slice(colon + 1)
        if (name === "notice") {
            waiting = notices.some(notice => notice.id === thing) ? thing : ""
        } else if (name === "media" && media) {
            thing === "next" ? Media.next() : thing === "previous" ? Media.previous() : Media.toggle()
        } else if (actions.includes(name)) {
            // The person already confirmed it there.
            looking = true
            PowerActions.look(powerNames[name])
        }
    }
}
