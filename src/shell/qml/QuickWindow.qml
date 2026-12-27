import QtQuick
import Orla.Services
import Orla.Settings
import Orla.Shell

// The quick panel, which the bar or the dock opens.
PanelWindow {
    id: root

    required property MenuWindow menu
    required property MenuLists lists

    function toggle(surface, place, item) {
        if (visible && owner === surface) {
            close()
            return
        }
        content.reset()
        openAt(surface, place, item)
        Discs.measure()
    }

    title: qsTr("Quick settings")
    panel: content
    onLeft: content.clear()

    MediaOpener { id: player }
    QuickContent {
        id: content

        // Of this monitor, or of the only one that can change.
        readonly property string light: Brightness.count > 0 ? Brightness.nearest(root.output) : ""

        width: implicitWidth
        height: implicitHeight
        maximumWidth: root.roomWidth
        maximumHeight: root.roomHeight
        focus: true
        brightness: Brightness.count > 0 && light !== "" ? Brightness.of(light) : -1
        styleName: StyleNames.inUse !== "" ? StyleNames.inUse : qsTr("Custom")
        onBrightnessChosen: percent => Brightness.set(light, percent)
        onSettingsRequested: (section, thing) => {
            const from = root.owner
            root.choose(() => Shell.openSettings(section, from, thing))
        }
        onPlayerRequested: {
            const from = root.owner
            root.choose(() => player.open(from))
        }
        onLockRequested: root.choose(() => ScreenLock.lock())
        onTurnOffRequested: root.choose(() => Departure.begin(PowerActions.TurnOff))
        onProgramUsed: (id, from) => programs.use(id, from)
        onProgramMenuRequested: (id, from) => programs.openMenu(id, from)
        Keys.onEscapePressed: root.close()
    }
    // The menu of a program in the background, which that program sends when it is asked for.
    QtObject {
        id: programs

        property string program: ""
        property Item place: null
        // The menu begins at its first line, on every level.
        property bool byKeyboard: false
        // Between two levels of the same menu.
        property bool moves: false

        function spot() {
            const at = place?.mapToItem(null, 0, place.height) ?? Qt.point(0, 0)
            return Qt.point(Math.round(at.x), Math.round(at.y))
        }
        function openMenu(id, from) {
            program = id
            place = from
            byKeyboard = from.visualFocus
            BackgroundPrograms.openMenu(id, spot())
        }
        // Its window can take the focus with the token. The panel stays until the program does something, because many only
        // have a menu.
        function use(id, from) {
            program = id
            place = from
            byKeyboard = from.visualFocus
            const entry = BackgroundPrograms.all.find(one => one.id === id)
            if (!entry) {
                return
            }
            if (entry.onlyMenu) {
                openMenu(id, from)
                return
            }
            Shell.withToken(root, entry.application, token => BackgroundPrograms.use(id, token, spot()))
        }
        function choose(line) {
            const id = program
            moves = true
            const owner = root.owner
            const application = BackgroundPrograms.all.find(one => one.id === id)?.application ?? ""
            root.choose(() => Shell.withToken(owner, application, token => {
                BackgroundPrograms.prepare(id, token)
                BackgroundPrograms.menu.choose(line)
                BackgroundPrograms.menu.leave()
                moves = false
            }))
        }
    }
    Connections {
        target: BackgroundPrograms
        function onUsed(id) {
            if (id === programs.program) {
                root.close()
            }
        }
    }
    Connections {
        target: BackgroundPrograms.menu
        function onShown(name, lines) {
            programs.moves = false
            // The person may be somewhere else by now.
            if (root.visible && programs.place) {
                const at = programs.spot()
                root.menu.openAt(root, { x: at.x, y: at.y }, root.lists.ofProgram(name, lines, () => programs.moves = true,
                    BackgroundPrograms.menu, line => programs.choose(line)), "program", { visualFocus: programs.byKeyboard })
            } else {
                BackgroundPrograms.menu.leave()
            }
        }
        function onFailed() { programs.moves = false }
    }
    Connections {
        target: root.menu
        function onLeft() {
            Qt.callLater(() => {
                if (!root.menu.visible && !programs.moves) {
                    BackgroundPrograms.menu.leave()
                }
            })
        }
    }
}
