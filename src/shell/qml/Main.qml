pragma ComponentBehavior: Bound
import QtQml
import QtQuick
import Orla
import Orla.Calendar
import Orla.Files
import Orla.Services
import Orla.Settings
import Orla.Shell
import Orla.Surfaces

// The shell: what each monitor has, and the windows that exist only once.
QtObject {
    id: root

    // The one with the dock.
    property ScreenSurfaces primary: null

    property AppearanceFollower follower: AppearanceFollower {}
    property Binding blur: Binding {
        target: Theme
        property: "blurAvailable"
        value: BlurCapability.available && !Shell.safe
    }
    // Nothing is read while nobody can see it.
    property Binding load: Binding {
        target: ComputerLoad
        property: "active"
        value: Desktop.performance && !ScreenLock.locked
    }
    property Binding loadPace: Binding {
        target: ComputerLoad
        property: "saving"
        value: Theme.powerSaving
    }
    property WallpaperRotation rotation: WallpaperRotation {
        minutes: Desktop.wallpaperMinutes
    }
    property WallpaperCopies copies: WallpaperCopies {}
    property PointerSize pointer: PointerSize {
        big: Appearance.bigPointer
    }
    property FileWorks works: FileWorks {
        desktop: root.primary?.background ?? null
        icons: root.primary?.background.icons ?? null
        onMessage: text => root.message.say(text)
    }
    property MenuLists lists: MenuLists {
        works: root.works
        onRenameRequested: desktop => (root.surfacesOf(root.menu.output) ?? root.primary)?.overview.rename(desktop)
        onMessageRequested: text => root.message.say(text)
        onWelcomeRequested: root.welcoming = true
    }
    property MenuWindow menu: MenuWindow {}
    property LauncherWindow launcher: LauncherWindow {
        output: root.primary?.name ?? ""
        menu: root.menu
        lists: root.lists
        works: root.works
    }
    property MessageWindow message: MessageWindow {
        output: root.primary?.name ?? ""
        metrics: root.primary?.metrics ?? Shell.layout(Desktop.arrangement, Qt.rect(0, 0, 0, 0), 0, false)
        below: root.work.taken
    }
    property WorkWindow work: WorkWindow {
        output: root.primary?.name ?? ""
        metrics: root.message.metrics
        waits: root.works.conflict.asks
    }
    property QuickWindow quick: QuickWindow {
        menu: root.menu
        lists: root.lists
        // Its own menu is over it.
        stays: root.question.visible || (root.menu.visible && root.menu.owner === root.quick)
    }
    property CalendarWindow calendar: CalendarWindow {
        menu: root.menu
        onNoticeOpened: (notice, from) => root.openNotice(notice, from)
        onNoticeChosen: (notice, action, from) => root.chooseInNotice(notice, action, from)
    }
    property NoticesWindow cards: NoticesWindow {
        output: root.primary?.name ?? ""
        metrics: root.message.metrics
        onOpened: notice => root.openNotice(notice, root.cards)
        onChosen: (notice, action) => root.chooseInNotice(notice, action, root.cards)
    }
    property QuestionWindow question: QuestionWindow {
        place: () => root.quick.visible ? root.quick.output
            : (root.surfacesOf(Shell.outputOf(Shell.activeWindow.id)) ?? root.primary)?.name ?? ""
        others: root.works.questions
        questions: [
            DisplayQuestion {},
            PermissionQuestion {},
            PasswordQuestion {},
            DiscQuestion {},
            PairingQuestion {},
            PowerQuestion {}
        ]
    }
    property LockContent lock: LockContent {
        onNoticeOpened: notice => root.openNotice(notice, root.primary?.bar ?? null)
    }
    property LockAppearance lockAppearance: LockAppearance {
        minutes: LockPreferences.minutes
        values: ({
            Wallpaper: Wallpapers.picture(LockPreferences.wallpaper || Wallpapers.ofDesktop(Shell.currentDesktop), Appearance.dark).toString(),
            Blur: LockPreferences.blur, Clock: LockPreferences.clock, Hours24: Desktop.hours24, Dark: Appearance.dark,
            Accent: Appearance.accent, CustomAccent: Appearance.customAccent.toString(), Font: Appearance.font,
            TextScale: Appearance.textScale, HighContrast: Appearance.highContrast, ReducedMotion: !Appearance.motion,
            PowerSaving: Appearance.powerSaving,
            FaceSymbol: OwnAccount.symbol, FacePicture: OwnAccount.picture.toString(), FaceAccent: OwnAccount.accent
        })
        onTimeWritten: ScreenLock.configure()
    }
    property Connections locking: Connections {
        target: ScreenLock
        function onFailed() { root.message.say(qsTr("The session could not be locked")) }
        // Nothing goes on behind the question for the password.
        function onChanged() {
            if (ScreenLock.locked) {
                Overview.hide()
            }
        }
    }
    property Connections switching: Connections {
        target: LoginScreen
        function onFailed() { root.message.say(qsTr("The login screen did not open")) }
    }
    // Nothing else asks for it.
    readonly property QtObject guard: SleepGuard
    property IdleScreen idle: IdleScreen {
        time: KeepAwake.active ? 0 : PowerPreferences.screenOff * 60000
    }
    property MeterWindow meter: MeterWindow {
        output: root.primary?.name ?? ""
        metrics: root.message.metrics
        below: root.work.taken
    }
    property Levels levels: Levels {
        meter: root.meter
    }
    property SoundFilter filter: SoundFilter {
        available: Sound.available
        gains: Sound.equalizer
        mono: Sound.mono
    }
    property NightLightKeeper night: NightLightKeeper {
        active: NightLight.active
        temperature: NightLight.temperature
    }
    property PreviewWindow preview: PreviewWindow {
        place: WindowPlaces.preview
    }
    property LayoutsWindow layouts: LayoutsWindow {}
    property OfferWindow offer: OfferWindow {
        place: WindowPlaces.offer
    }
    property OverviewDrag drag: OverviewDrag {}
    property Binding movement: Binding {
        target: Overview
        property: "movement"
        value: Theme.windowDuration
    }
    // While the overview is open and nothing else of the shell needs the keyboard, it goes back to it. KWin gives it to
    // a window when a menu closes, for example.
    property OverviewWindow overviewInUse: null
    // At first KWin gives it to any monitor. It belongs to the one with the active window.
    property bool overviewBegins: false
    readonly property bool overviewWaits: Overview.open && !menu.visible && !quick.visible && !calendar.visible && !question.visible && !launcher.visible && overviewInUse !== null
        && !overviewInUse.active && !primary?.bar.hasKeyboard && !primary?.dock?.hasKeyboard
    onOverviewWaitsChanged: Qt.callLater(giveKeyboard)

    // The compositor may tell which window is the active one only after the key that opens the overview.
    readonly property string windowInUse: Shell.activeWindow.id
    onWindowInUseChanged: {
        if (overviewBegins && Overview.requested && windowInUse !== "") {
            chooseOverview()
        }
    }

    function chooseOverview() {
        overviewInUse = (surfacesOf(Shell.outputOf(Shell.activeWindow.id)) ?? primary)?.overview ?? null
    }
    function giveKeyboard() {
        if (overviewWaits) {
            overviewInUse.requestActivate()
        }
    }
    function useOverview(overview) {
        if (overview === overviewInUse) {
            overviewBegins = false
        } else if (overviewBegins) {
            Qt.callLater(giveKeyboard)
        } else {
            overviewInUse = overview
        }
    }
    // Its program does it, or its application comes to the front. A notice of Orla leads to the place where it is solved.
    // "from" is the window of the shell where the person asked. Another program gives a token instead.
    function openNotice(notice, from, given = "") {
        if (isOwn(notice)) {
            if (OwnNotices.act(notice.id)) {
                return
            }
            Notices.open(notice.id)
            const day = Reminders.dayOf(notice.id)
            if (CountdownBell.isOwn(notice.id)) {
                Shell.openClock(true, from, given)
                return
            } else if (day !== "") {
                Shell.openCalendar(day, from, given)
                return
            }
            const [section, thing] = OwnNotices.placeOf(notice.id)
            if (section === "net" && Network.needsEntry && Network.entryAddress !== "") {
                Shell.openAddress(Network.entryAddress, from, given)
            } else if (section !== "") {
                Shell.openSettings(section, from, thing, given)
            }
            return
        }
        withToken(from, given, notice.application, token => {
            if (!Notices.open(notice.id, token)) {
                Shell.turnTo(notice.application, token)
            }
        })
    }
    // Orla tells it, also when it is about one of its applications.
    function isOwn(notice) {
        return notice.id.startsWith("orla-")
    }
    function chooseInNotice(notice, action, from, given = "") {
        if (isOwn(notice)) {
            OwnNotices.act(notice.id, action)
            return
        }
        withToken(from, given, notice.application, token => Notices.choose(notice.id, action, token))
    }
    function withToken(from, given, application, run) {
        if (given !== "") {
            run(given)
        } else {
            Shell.withToken(from, application, run)
        }
    }
    function surfacesOf(output) {
        for (let i = 0; i < screens.count; ++i) {
            const surfaces = screens.objectAt(i) as ScreenSurfaces
            if (surfaces?.name === output) {
                return surfaces
            }
        }
        return null
    }

    // The first time of this person, or again because they asked. It exists only for that.
    property bool welcoming: false
    readonly property WelcomeWindow welcome: welcomeMaker.object as WelcomeWindow
    property Instantiator welcomeMaker: Instantiator {
        active: root.welcoming

        WelcomeWindow {
            output: root.primary?.name ?? ""
            returning: Desktop.welcomed
            waits: root.question.visible
            onFinished: Desktop.welcomed = true
            // Not while it still says so.
            onClosed: Qt.callLater(() => root.welcoming = false)
        }
    }
    // The safe mode keeps nothing, and is no moment for it.
    Component.onCompleted: welcoming = !Desktop.welcomed && !Shell.safe

    // Those that a person opens most come first.
    property Rehearsal rehearsal: Rehearsal {
        output: root.primary?.name ?? ""
        Component.onCompleted: add([root.launcher, root.quick, root.menu, root.calendar, root.meter, root.cards, root.message, root.offer,
            root.preview, root.layouts].map(window => window.layerSurface))
    }

    property Connections overview: Connections {
        target: Overview
        function onRequestedChanged() {
            root.menu.close()
            root.quick.close()
            root.calendar.close()
            root.layouts.hide()
            if (Overview.requested) {
                root.launcher.hide()
                root.overviewBegins = true
                root.chooseOverview()
            } else {
                root.overviewInUse = null
            }
        }
        function onMessage(text) { root.message.say(text) }
    }
    property Connections frames: Connections {
        target: WindowPlaces
        function onMenuRequested(window, position) {
            const spot = Shell.locate(window, position)
            root.layouts.hide()
            const surfaces = root.surfacesOf(spot.output)
            if (surfaces) {
                root.menu.openAt(surfaces.background, spot.area, root.lists.ofWindow(Shell.window(window)), "window", null)
            }
        }
        function onLayoutsRequested(window, position, keyboard) {
            if (!root.menu.visible) {
                root.layouts.openFor(window, Shell.locate(window, position), keyboard)
            }
        }
        function onLayoutsLeft() { root.layouts.leave() }
    }
    property Instantiator screens: Instantiator {
        model: Shell.outputs

        ScreenSurfaces {
            id: surfaces

            menu: root.menu
            lists: root.lists
            launcher: root.launcher
            quick: root.quick
            calendar: root.calendar
            levels: root.levels
            drag: root.drag
            works: root.works
            onPrimaryChanged: choose()
            Component.onCompleted: {
                choose()
                root.rehearsal.add([overview.layerSurface])
            }

            readonly property Connections use: Connections {
                target: surfaces.overview
                function onActiveChanged() {
                    if (surfaces.overview.active) {
                        root.useOverview(surfaces.overview)
                    }
                }
            }

            function choose() {
                if (primary) {
                    root.primary = surfaces
                } else if (root.primary === surfaces) {
                    root.primary = null
                }
            }
        }
    }
    property Connections commands: Connections {
        target: Commands
        function onLauncherRequested() {
            if (!root.welcome?.take("launch")) {
                root.launcher.toggle()
            }
        }
        function onBarRequested() { root.primary?.focusBar() }
        function onDockRequested() { root.primary?.dock?.focusDock() }
        function onLeaveRequested() { Shell.leave() }
        function onSettingsRequested(section, activationToken) { Shell.openSettings(section, null, "", activationToken) }
        function onNewDesktopRequested() { Shell.addDesktopBehind() }
        function onDesktopNameRequested(id, name) { Shell.renameDesktop(id, name) }
        function onDesktopStepRequested(id, step) {
            const place = Shell.desktopStates.findIndex(desktop => desktop.id === id)
            if (place >= 0) {
                WindowPlaces.moveDesktop(id, place + step)
            }
        }
        function onDesktopRemovalRequested(id) { Shell.removeDesktop(id) }
        function onArrangementRequested(kind) { WindowPlaces.arrange(kind) }
        function onWallpaperRequested(id) { Desktop.setDesktopWallpaper(Shell.currentDesktop, id) }
        function onOverviewRequested() {
            if (!root.welcome?.take("overview")) {
                Overview.toggle()
            }
        }
        function onWelcomeRequested() { root.welcoming = true }
    }
    // The person was in the application of the notices.
    property Connections noticeCommands: Connections {
        target: NoticeCommands
        function onOpenRequested(id, activationToken) { root.openNotice(Notices.named(id), null, activationToken) }
        function onChoiceRequested(id, action, activationToken) { root.chooseInNotice(Notices.named(id), action, null, activationToken) }
    }
    property Binding movingFiles: Binding {
        target: Shell
        property: "movingFiles"
        value: FileOperations.working
    }
    property Binding state: Binding {
        target: Commands
        property: "state"
        value: JSON.stringify({ desktops: Shell.desktopStates, arranges: WindowPlaces.available, prepared: root.rehearsal.finished })
    }
    // The keys also go to the actions of the script, so it has to be there. Without it, the others get theirs later.
    property Timer keys: Timer {
        interval: WindowPlaces.available ? 0 : 5000
        running: true
        onTriggered: Shortcuts.assign()
    }
    property Connections shortcuts: Connections {
        target: Shortcuts
        function onPressed(id, activationToken) {
            if (root.welcome?.take(id)) {
                return
            }
            switch (id) {
            case "launch":
                root.launcher.toggle()
                break
            case "terminal":
                Shell.openPlace("terminal", activationToken)
                break
            case "overview":
                Overview.toggle()
                break
            case "cal":
                root.primary?.openCalendar()
                break
            case "files":
                Shell.openPlace("org.orla.Files.desktop", activationToken)
                break
            case "settings":
                Shell.openPlace("org.orla.Settings.desktop", activationToken)
                break
            case "power":
                // Locked, the button does nothing: the lock screen has its own way.
                if (!ScreenLock.locked) {
                    Departure.begin(PowerActions.TurnOff)
                }
                break
            case "deskNew":
                Shell.addDesktop()
                break
            case "volUp":
                root.levels.stepVolume(5)
                break
            case "volDown":
                root.levels.stepVolume(-5)
                break
            case "mute":
                root.levels.toggleSound()
                break
            case "mic":
                root.levels.toggleMicrophone()
                break
            case "lightUp":
                root.levels.stepBrightness(10)
                break
            case "lightDown":
                root.levels.stepBrightness(-10)
                break
            case "play":
                Media.toggle()
                break
            case "pause":
                Media.pause()
                break
            case "stop":
                Media.stop()
                break
            case "next":
                Media.next()
                break
            case "previous":
                Media.previous()
                break
            }
        }
    }
    // Nobody else in the room asked to hear it.
    property Connections phones: Connections {
        target: Sound
        function onOutputLost() { Media.pause() }
    }
    // The keys find what plays without waiting for the quick panel.
    readonly property QtObject media: Media
    property Connections networks: Connections {
        target: Network
        function onJoined(name) { root.message.say(NetworkNames.joined(name)) }
        function onFailed(name, reason) { root.message.say(NetworkNames.failure(name, reason)) }
    }
    property Connections devices: Connections {
        target: Bluetooth
        function onJoined(name) {
            Sound.play("link")
            root.message.say(BluetoothNames.joined(name))
        }
        function onLeft() { Sound.play("unlink") }
        function onFailed(name, reason) { root.message.say(BluetoothNames.failure(name, reason)) }
    }
    property Connections discs: Connections {
        target: Discs
        function onOpened(name, folder) {
            const from = root.quick.owner ?? root.primary?.bar ?? null
            root.quick.close()
            Shell.openFolder(Places.urlOf(folder), from)
        }
        function onOpenedToRead(name) { root.message.say(DiscNames.toRead(name)) }
        function onFailed(name, reason, programs) { root.message.say(DiscNames.failure(name, reason, programs)) }
    }
    property Connections programs: Connections {
        target: BackgroundPrograms
        function onFailed(name) { root.message.say(qsTr("%1 did not answer").arg(name)) }
    }
    property Connections permissions: Connections {
        target: Permissions
        function onDenied() { root.message.say(qsTr("The change was not allowed")) }
    }
    // Nothing else asks for it before it has something to say.
    readonly property QtObject own: OwnNotices
    // And these wait for the events of the calendar.
    readonly property QtObject reminders: Reminders
    property Connections arrivals: Connections {
        target: Notices
        function onAppeared() {
            // Many at once are one sound.
            if (!root.chime.running) {
                root.chime.start()
                Sound.play("notice")
            }
        }
    }
    property Timer chime: Timer { interval: 1000 }
    // The windows that were already there, and what opens with the session, come without a sound.
    property Timer settling: Timer { interval: 3000; running: true }
    property Connections windows: Connections {
        target: Shell
        function onWindowOpened() {
            if (!root.settling.running && !ScreenLock.locked) {
                Sound.play("open")
            }
        }
    }
    // The timer of the clock.
    property Connections bell: Connections {
        target: CountdownBell
        function onRang() {
            // In the place of the sound of its notice.
            root.chime.restart()
            Sound.play("alarm")
        }
    }
    property Connections departure: Connections {
        target: Departure
        function onMessage(text) { root.message.say(text) }
    }
    property Connections monitors: Connections {
        target: DisplayKeeper
        function onFailed() { root.message.say(qsTr("The screen could not be changed")) }
    }
    // The saving mode of the computer also changes how Orla looks.
    readonly property QtObject mode: PowerMode
    property Connections messages: Connections {
        target: Shell
        function onMessage(text) { root.message.say(text) }
    }
}
