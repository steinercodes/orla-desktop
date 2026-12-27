pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.App
import Orla.Files

// The window of the application: design/Midia.dc.html.
AppWindow {
    id: root

    readonly property bool isFull: visibility === Window.FullScreen
    // From the edge of the frame, where the design counts from the edge of the window.
    readonly property real edge: isFull ? 0 : Theme.sheetMargin - Theme.frameSide
    // In the full screen the bar only is there while somebody needs it.
    readonly property bool hasBar: !isFull || !Player.playing || !Player.film || recent.running || bar.hovered || usesKeys
    // Somebody went to one of the buttons with the keyboard.
    readonly property bool usesKeys: (activeFocusItem as T.Control)?.visualFocus ?? false
    // Nobody asked for one yet, and the first of the library waits on the stage.
    readonly property bool isIdle: Player.track.url.toString() === ""
    readonly property bool hasFirst: Library.count > Library.videos || !Library.loading && Library.count > 0

    function choose(track: url) {
        if (Player.isOnStage(track)) {
            Player.toggle()
        } else {
            Player.load(track, true)
        }
    }
    function openFiles(files) {
        const refused = Player.open(files)
        if (refused > 0) {
            message.say(refused < files.length ? qsTr("%n of them cannot be played", "", refused)
                : files.length === 1 ? qsTr("“%1” cannot be played").arg(Places.entryOf(files[0]).name || files[0]) : qsTr("None of them can be played"))
        }
    }
    function bring(files) {
        const good = Library.among(files)
        const from = good.filter(file => !Library.isHome(file))
        const refused = files.length - good.length
        const reason = refused === 0 ? "" : refused === 1 ? qsTr("“%1” cannot be played").arg(Places.entryOf(files.find(file => Library.among([file]).length === 0)).name)
            : qsTr("%n of them cannot be played", "", refused)
        if (from.length === 0) {
            message.say(reason !== "" ? reason : qsTr("Already in the library"))
            return
        }
        bringing.reason = reason
        for (const videos of [false, true]) {
            const some = from.filter(file => Library.isVideo(file) === videos)
            const to = some.length > 0 ? Library.folderForNew(videos) : ""
            if (some.length > 0 && to.toString() === "") {
                message.say(videos ? qsTr("There is no folder for videos") : qsTr("There is no folder for music"))
            } else if (some.length > 0) {
                FileOperations.copy(some, to)
            }
        }
    }
    function setFull(full) {
        if (full) {
            showFullScreen()
        } else if (isFull) {
            showNormal()
        }
        rest.forceActiveFocus(Qt.OtherFocusReason)
    }
    function menuOf(track: url): var {
        const isCurrent = Player.isOnStage(track)
        return [
            isCurrent && Player.playing ? { label: qsTr("Pause"), symbol: "pause", keys: qsTr("Space"), run: () => Player.pause() }
                : { label: qsTr("Play"), symbol: "play", keys: isCurrent ? qsTr("Space") : qsTr("Enter"), run: () => isCurrent ? Player.play() : Player.load(track, true) },
            { label: qsTr("Show in its folder"), symbol: "folder", run: () => FileManager.show([track], root) },
            { label: qsTr("Properties"), symbol: "info", run: () => {
                const dialog = facts.createObject(root.contentItem)
                dialog.closed.connect(() => dialog.destroy())
                dialog.show([Places.entryOf(track)])
            } }
        ]
    }
    // What leaves a narrow window is still here.
    function menuOfStage(): var {
        return [
            Player.playing ? { label: qsTr("Pause"), symbol: "pause", keys: qsTr("Space"), run: () => Player.pause() }
                : { label: qsTr("Play"), symbol: "play", keys: qsTr("Space"), disabled: isIdle && Library.count === 0, run: () => Player.play() },
            { label: isFull ? qsTr("Leave the full screen") : qsTr("Full screen"), symbol: "screen", keys: "F", run: () => root.setFull(!root.isFull) },
            ...(isNarrow ? [
                { separator: true },
                { label: qsTr("Any order"), symbol: "shuffle", checked: Player.shuffled, run: () => Player.shuffled = !Player.shuffled },
                { label: qsTr("Repeat"), symbol: "repeat", checked: Player.repeats, run: () => Player.repeats = !Player.repeats },
                { label: qsTr("Import audio"), symbol: "upload", run: () => root.askForFiles() }
            ] : [])
        ]
    }
    function askForFiles() {
        chooser.createObject(root, { transientParent: root })
    }
    function press(event): bool {
        // Whoever goes to another place wants to see it, and Tab only finds buttons that are there.
        if (isFull) {
            recent.restart()
        }
        if (event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier)) {
            return false
        }
        const action = new Map([
            [Qt.Key_Space, () => event.isAutoRepeat || Player.toggle()],
            [Qt.Key_Left, () => Player.seek(Player.position - Theme.mediaStep)],
            [Qt.Key_Right, () => Player.seek(Player.position + Theme.mediaStep)],
            [Qt.Key_N, () => event.isAutoRepeat || Player.next()],
            [Qt.Key_P, () => event.isAutoRepeat || Player.previous()],
            [Qt.Key_F, () => event.isAutoRepeat || root.setFull(!root.isFull)],
            [Qt.Key_F11, () => event.isAutoRepeat || root.setFull(!root.isFull)],
            [Qt.Key_Menu, () => menu.openAt(stage.x + sheet.x + Theme.mediaPadding, sheet.y + Theme.mediaTitleTop, root.menuOfStage(), root.activeFocusItem, true)]
        ]).get(event.key)
        if (event.key === Qt.Key_Escape && isFull) {
            setFull(false)
            return true
        }
        action?.()
        return action !== undefined
    }

    title: qsTr("Media")
    // Of dados/aplicativos.json.
    preferredSize: Qt.size(860, 580)
    minimumWidth: 400 - 2 * Theme.frameSide
    minimumHeight: 420 - Theme.frameTop - Theme.frameSide
    onRequested: files => {
        // Without a file it only comes to the front.
        if (files.length > 0) {
            openFiles(files)
        }
    }
    onHasFirstChanged: {
        if (hasFirst && isIdle) {
            Player.load(Library.track(0).url, false)
        }
    }
    Component.onCompleted: {
        if (hasFirst && isIdle) {
            Player.load(Library.track(0).url, false)
        }
        side.show()
    }

    FocusScope {
        id: keys

        anchors.fill: parent
        focus: true
        Keys.onPressed: event => event.accepted = root.press(event)

        // Has the keyboard while no button has it.
        Item {
            id: rest

            focus: true
        }
        TrackSide {
            id: side

            visible: !root.isFull
            width: implicitWidth
            height: parent.height
            folded: root.isNarrow
            onChosen: track => root.choose(track)
            onBringWanted: root.askForFiles()
            onMenuWanted: (track, x, y, byKeyboard) => menu.openAt(x, y, root.menuOf(track), root.activeFocusItem, byKeyboard)
        }
        ContentSheet {
            id: sheet

            x: root.isFull ? 0 : side.width
            y: root.isFull ? 0 : Theme.contentLine
            width: parent.width - x - root.edge
            height: parent.height - y - root.edge
            radius: root.isFull ? 0 : Theme.sheetRadius

            Stage {
                id: stage

                width: parent.width
                height: parent.height - (root.isFull ? 0 : bar.height)
                radius: sheet.radius
                onMenuWanted: (x, y, byKeyboard) => menu.openAt(x, y, root.menuOfStage(), root.activeFocusItem, byKeyboard)

                HoverHandler {
                    readonly property point place: point.position

                    enabled: root.isFull
                    cursorShape: root.hasBar ? Qt.ArrowCursor : Qt.BlankCursor
                    // Only when it is another place: this also hears of each picture that is drawn.
                    onPlaceChanged: recent.restart()
                }
            }
            PlayerBar {
                id: bar

                readonly property alias hovered: over.hovered

                y: parent.height - height
                width: parent.width
                visible: root.hasBar
                narrow: root.isNarrow
                medium: root.isMedium
                floats: root.isFull

                HoverHandler { id: over }
            }
            AppMessage {
                id: message

                // Never over the buttons.
                parent: free
            }
            Item {
                id: free

                width: parent.width
                height: parent.height - (root.hasBar ? bar.height : 0)
            }
        }
    }
    Timer {
        id: recent

        interval: Theme.mediaBarStay
    }
    FileDropArea {
        id: drop

        // One that is already in the library has nowhere to go.
        readonly property bool takes: containsDrag && files.some(file => !Library.isHome(file))

        anchors.fill: parent
        onDropped: event => {
            event.accept(Qt.CopyAction)
            root.bring(files)
        }
    }
    Rectangle {
        x: sheet.x
        y: sheet.y
        width: sheet.width
        height: sheet.height
        visible: drop.takes
        radius: sheet.radius
        color: "transparent"
        border.width: Theme.dropLine
        border.color: Theme.accent
    }
    AwakeRequest {
        active: Player.playing && Player.film
        reason: qsTr("Playing a video")
    }
    FileImport {
        id: bringing

        onSaid: text => message.say(text)
        onArrived: files => tell(Library.isVideo(files[0]) ? qsTr("%n video(s) imported", "", files.length) : qsTr("%n song(s) imported", "", files.length))
    }
    Connections {
        target: Player
        function onFailed(track) { message.say(qsTr("“%1” cannot be played").arg(track.title)) }
    }
    Component {
        id: chooser

        SoundChooser {
            onChosen: files => root.bring(files)
        }
    }
    Component {
        id: facts

        TrackFacts {}
    }
    AppMenu { id: menu }
}
