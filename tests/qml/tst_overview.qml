import QtQuick
import QtTest
import Orla
import Orla.Shell

// Spec 0015, R7, R9 and R12: what the shell draws of the overview, with invented windows, by keyboard, with the mouse and
// as an assistive program reads it.
TestCase {
    id: suite

    name: "Overview"
    when: windowShown
    width: 1440
    height: 900
    visible: true

    Component { id: spyType; SignalSpy {} }
    Component { id: contentType
        OverviewContent {
            width: suite.width
            height: suite.height
            windows: samples.cells
            windowCount: 3
            desktops: samples.places
            room: Qt.rect(0, 50, 1440, 774)
            miniature: Qt.size(200, 125)
            windowsTop: 241
            output: "DP-1"
        }
    }
    Component { id: otherType; Window { width: 10; height: 10; visible: true; transientParent: null } }
    readonly property OverviewDrag drag: OverviewDrag {}

    function init() {
        Theme.motionRequested = false
        samples.fillOverview(["First", "Second", "Third"], ["One", "Two"])
        drag.stop()
    }
    function cleanup() {
        Theme.textScale = 100
        Theme.highContrast = false
        mouseMove(suite, 700, 860)
    }

    function make(properties) {
        const content = createTemporaryObject(contentType, suite, Object.assign({ drag: drag }, properties || {}))
        verify(content)
        waitForRendering(content)
        content.reset("Second")
        return content
    }
    // Another window is in use while "action" happens, as for a moment after a shortcut of the desktop.
    function meanwhile(action) {
        const other = createTemporaryObject(otherType, suite)
        other.requestActivate()
        tryVerify(() => !suite.Window.active)
        action()
        wait(0)
        suite.Window.window.requestActivate()
        tryVerify(() => suite.Window.active)
    }
    function spyOn(target, signalName) {
        return createTemporaryObject(spyType, suite, { target: target, signalName: signalName })
    }
    function descendants(item, condition) {
        let found = []
        for (const child of item.children) {
            if (child.visible) {
                found = found.concat(condition(child) ? [child] : [], descendants(child, condition))
            }
        }
        return found
    }
    function outline(item) {
        return descendants(item, child => {
            const read = reader.read(child)
            return read.name && !read.invisible && read.role !== "Client" && !child.Accessible.ignored
        }).map(child => reader.read(child)).map(read => `${read.role}: ${read.name}`)
    }
    function named(content, name) {
        const found = descendants(content, child => reader.read(child).name === name && !child.Accessible.ignored)
        verify(found.length === 1, `${found.length} items with the name ${name}`)
        return found[0]
    }
    function focused() {
        return reader.read(suite.Window.activeFocusItem).name
    }
    function press(...keys) {
        keys.forEach(key => keyClick(key))
        return focused()
    }

    function test_isRead() {
        const content = make()
        compare(reader.read(content).role, "Pane")
        compare(reader.read(content).name, "Visão geral")
        compare(outline(content), ["Button: Fechar a visão geral", "Button: Ir para First", "Button: Ir para Second", "Button: Ir para Third",
            "Grouping: Áreas de trabalho", "RadioButton: Ir para One", "Button: Renomear One", "RadioButton: Ir para Two",
            "Button: Renomear Two", "Button: Nova área", "ToolBar: Organizar as janelas", "Button: Em grade", "Button: Lado a lado", "Button: Em cascata",
            "Button: Fechar todas"])
        verify(reader.read(named(content, "Ir para One")).checked)
        verify(!reader.read(named(content, "Ir para Two")).checked)
        verify(!named(content, "Fechar todas").Accessible.ignored)
        // Those that close are only there when they are in use, for everybody.
        compare(press(Qt.Key_Tab), "Fechar Second")
        verify(!reader.read(suite.Window.activeFocusItem).invisible)
        const chosen = spyOn(content, "windowChosen")
        verify(reader.activate(named(content, "Ir para Third")))
        compare(chosen.signalArguments[0][0], "Third")
        const closed = spyOn(content, "closed")
        verify(reader.activate(named(content, "Fechar a visão geral")))
        compare(closed.count, 1)
    }

    function test_arrowsGoWhereAPersonLooks() {
        const content = make()
        // The window that was in use, without a ring until there is a key.
        compare(focused(), "Ir para Second")
        verify(!suite.Window.activeFocusItem.visualFocus)
        compare(press(Qt.Key_Right), "Ir para Third")
        verify(suite.Window.activeFocusItem.visualFocus)
        compare(press(Qt.Key_Right), "Ir para Third")
        compare(press(Qt.Key_Left, Qt.Key_Left), "Ir para First")
        compare(press(Qt.Key_Up), "Ir para One")
        compare(press(Qt.Key_Right, Qt.Key_Right), "Nova área")
        compare(press(Qt.Key_Down, Qt.Key_Down), "Fechar todas")
        compare(press(Qt.Key_Left), "Em cascata")
        compare(press(Qt.Key_Down), "Em cascata")
        compare(press(Qt.Key_Tab), "Fechar todas")
    }

    function test_everythingByKeyboard() {
        const content = make()
        const signals = ["windowChosen", "windowClosed", "windowMenuRequested", "desktopChosen", "desktopAdded", "desktopRemoved",
            "desktopRenamed", "desktopMenuRequested", "arranged", "allClosed", "closed"]
        const spies = {}
        signals.forEach(name => { spies[name] = spyOn(content, name) })
        verify(!suite.Window.activeFocusItem.visualFocus)
        press(Qt.Key_Return, Qt.Key_Space, Qt.Key_Delete, Qt.Key_Menu)
        // From here on the person uses the keyboard, and the menu begins with a marked line.
        verify(suite.Window.activeFocusItem.visualFocus)
        compare(spies.windowChosen.signalArguments.map(all => all[0]), ["Second", "Second"])
        compare(spies.windowClosed.signalArguments[0][0], "Second")
        compare(spies.windowMenuRequested.signalArguments[0][0], "Second")
        compare(spies.windowMenuRequested.signalArguments[0][1], Qt.point(530, 420))
        compare(press(Qt.Key_Up), "Ir para One")
        press(Qt.Key_Right, Qt.Key_Return, Qt.Key_Delete, Qt.Key_Menu)
        compare(spies.desktopChosen.signalArguments[0][0], "Two")
        compare(spies.desktopRemoved.signalArguments[0][0], "Two")
        compare(spies.desktopMenuRequested.signalArguments[0][0].id, "Two")
        press(Qt.Key_Right, Qt.Key_Return)
        compare(spies.desktopAdded.count, 1)
        press(Qt.Key_Down, Qt.Key_Down)
        for (let i = 0; i < 3; ++i) {
            press(Qt.Key_Return, Qt.Key_Left)
        }
        press(Qt.Key_Return)
        compare(spies.allClosed.count, 1)
        compare(spies.arranged.signalArguments.map(all => all[0]), ["cascade", "columns", "grid"])
        compare(spies.closed.count, 0)
        press(Qt.Key_Escape)
        compare(spies.closed.count, 1)
    }

    function test_nameIsWritten() {
        const content = make()
        const renamed = spyOn(content, "desktopRenamed")
        const closed = spyOn(content, "closed")
        press(Qt.Key_Up, Qt.Key_Right, Qt.Key_F2)
        compare(focused(), "Nome da área")
        // The keys of the overview belong to the text now.
        press(Qt.Key_Delete, Qt.Key_L, Qt.Key_E, Qt.Key_Left, Qt.Key_R)
        compare(suite.Window.activeFocusItem.text, "lre")
        press(Qt.Key_Return)
        compare(renamed.signalArguments.map(all => [all[0], all[1]]), [["Two", "lre"]])
        compare(focused(), "Ir para Two")
        // Esc keeps the name, and the overview open.
        press(Qt.Key_F2, Qt.Key_X, Qt.Key_Escape)
        compare(renamed.count, 1)
        compare(closed.count, 0)
        compare(focused(), "Ir para Two")
        // A click elsewhere is enough to accept it, and an empty name changes nothing.
        mouseClick(named(content, "Renomear One"))
        compare(focused(), "Nome da área")
        press(Qt.Key_Y)
        mouseClick(named(content, "Ir para First"))
        compare(renamed.signalArguments[1][1], "y")
        mouseClick(named(content, "Renomear One"))
        press(Qt.Key_Delete, Qt.Key_Return)
        compare(renamed.count, 2)
        // The overview closes meanwhile.
        mouseClick(named(content, "Renomear One"))
        press(Qt.Key_Z)
        content.acceptName()
        compare(renamed.signalArguments[2][1], "z")
        compare(content.edited, "")
    }

    function test_dragToADesktop_data() {
        return [
            { tag: "desktop", x: 756, y: 125, target: "Two" },
            { tag: "new desktop", x: 936, y: 125, target: "new" },
            { tag: "nowhere", x: 1300, y: 600, target: "" }
        ]
    }
    function test_dragToADesktop(data) {
        const content = make()
        const chosen = spyOn(content, "windowChosen")
        const dragged = spyOn(content, "windowDragged")
        const dropped = spyOn(content, "windowDropped")
        content.origin = Qt.point(1000, 100)
        mousePress(content, 100, 400)
        mouseMove(content, 104, 400)
        verify(!drag.active)
        mouseMove(content, 160, 380)
        mouseMove(content, data.x, data.y)
        verify(drag.active)
        compare(drag.window.id, "First")
        compare(drag.target, data.target)
        // The middle of the window goes as far as the pointer, among all monitors.
        compare(dragged.signalArguments[dragged.count - 1][1], Qt.point(1000 + 190 + data.x - 100, 100 + 420 + data.y - 400))
        compare(content.areas.length, 2)
        mouseRelease(content, data.x, data.y)
        verify(!drag.active)
        compare(dropped.signalArguments.map(all => [all[0], all[1]]), [["First", data.target]])
        compare(chosen.count, 0)
        compare(content.areas.length, 1)
    }

    function test_dragIsGivenUp() {
        const content = make()
        const dropped = spyOn(content, "windowDropped")
        const closed = spyOn(content, "closed")
        mousePress(content, 100, 400)
        mouseMove(content, 160, 380)
        mouseMove(content, 756, 125)
        compare(drag.target, "Two")
        press(Qt.Key_Escape)
        verify(!drag.active)
        compare(dropped.signalArguments.map(all => [all[0], all[1]]), [["First", ""]])
        mouseRelease(content, 756, 125)
        compare(dropped.count, 1)
        compare(closed.count, 0)
        // And the next one works.
        mousePress(content, 100, 400)
        mouseMove(content, 160, 380)
        mouseMove(content, 756, 125)
        verify(drag.active)
        mouseRelease(content, 756, 125)
        compare(dropped.count, 2)
    }

    function test_mouse() {
        const content = make()
        const chosen = spyOn(content, "windowChosen")
        const closed = spyOn(content, "windowClosed")
        const left = spyOn(content, "closed")
        const menus = spyOn(content, "windowMenuRequested")
        const button = descendants(content, item => item instanceof RoundButton)[0]
        compare(button.opacity, 0)
        mouseMove(content, 200, 400)
        tryCompare(button, "opacity", 1)
        mouseClick(content, 200, 400)
        compare(chosen.signalArguments[0][0], "First")
        mouseClick(button)
        compare(closed.signalArguments[0][0], "First")
        mouseClick(content, 200, 400, Qt.RightButton)
        compare(menus.count, 1)
        compare(chosen.count, 1)
        // Only a click between the parts goes back to the desktop.
        mouseClick(content, 720, 800)
        compare(left.count, 0)
        mouseClick(content, 720, 600)
        compare(left.count, 1)
    }

    function test_onlyOneDesktopAndNoWindow() {
        samples.fillOverview([], ["One"])
        const content = make({ windowCount: 0 })
        compare(outline(content).slice(1), ["StaticText: Nenhuma janela nesta área", "Grouping: Áreas de trabalho", "RadioButton: Ir para One",
            "Button: Renomear One", "Button: Nova área", "ToolBar: Organizar as janelas", "Button: Em grade", "Button: Lado a lado",
            "Button: Em cascata", "Button: Fechar todas"])
        verify(reader.read(named(content, "Fechar todas")).disabled)
        const removed = spyOn(content, "desktopRemoved")
        compare(focused(), "Ir para One")
        // There are only buttons that do nothing below.
        compare(press(Qt.Key_Down), "Ir para One")
        verify(suite.Window.activeFocusItem.visualFocus)
        press(Qt.Key_Delete)
        compare(removed.count, 0)
    }

    function test_withoutTheScriptOfTheCompositor() {
        const content = make({ arranges: false })
        verify(reader.read(named(content, "Em grade")).disabled)
        verify(!reader.read(named(content, "Fechar todas")).disabled)
    }

    function test_windowsThatCannotClose() {
        samples.fillOverview(["Fixed"], ["One", "Two"])
        const content = make({ windowCount: 1 })
        const closed = spyOn(content, "windowClosed")
        press(Qt.Key_Delete)
        compare(closed.count, 0)
        verify(!outline(content).includes("Button: Fechar Fixed"))
    }

    function test_keyboardStaysWhenAWindowLeaves() {
        const content = make()
        press(Qt.Key_Right, Qt.Key_Left)
        samples.fillOverview(["First", "Third"], ["One", "Two"])
        tryVerify(() => focused() === "Ir para Third")
        verify(suite.Window.activeFocusItem.visualFocus)
        samples.fillOverview([], ["One", "Two"])
        tryVerify(() => focused() === "Ir para One")
        samples.fillOverview(["First"], ["One", "Two", "Three"])
        waitForRendering(content)
        compare(press(Qt.Key_Right, Qt.Key_Right), "Ir para Three")
        samples.fillOverview(["First"], ["One", "Two"])
        tryVerify(() => focused() === "Ir para Two")
    }

    function test_keyboardStaysWhenAWindowLeavesMeanwhile() {
        const content = make()
        meanwhile(() => samples.fillOverview([], ["One", "Two"]))
        compare(focused(), "Ir para One")
        compare(press(Qt.Key_Right), "Ir para Two")
        // What did not have it does not take it.
        samples.fillOverview(["First", "Second"], ["One", "Two"])
        waitForRendering(content)
        meanwhile(() => samples.fillOverview(["First"], ["One", "Two"]))
        compare(focused(), "Ir para Two")
    }

    function test_manyDesktopsScroll() {
        samples.fillOverview(["First"], Array.from({ length: 10 }, (_, i) => `Desktop ${i + 1}`))
        const content = make()
        press(Qt.Key_Up)
        for (let i = 0; i < 12; ++i) {
            press(Qt.Key_Right)
        }
        compare(focused(), "Nova área")
        const add = suite.Window.activeFocusItem
        verify(add.mapToItem(content, 0, 0).x + add.width <= content.width)
        for (let i = 0; i < 12; ++i) {
            press(Qt.Key_Left)
        }
        verify(suite.Window.activeFocusItem.mapToItem(content, 0, 0).x >= 0)
    }

    function test_largeTextFits() {
        Theme.textScale = 140
        samples.fillOverview(["A window with a title that has no end, because somebody wrote a whole sentence there"],
            ["A desktop with a long name", "Two"])
        const content = make({ width: 1280 })
        const tools = named(content, "Organizar as janelas")
        verify(tools.x >= 0 && tools.x + tools.width <= content.width)
        const labels = descendants(content, item => item instanceof ShadedLabel)
        const title = labels.find(label => label.text.startsWith("A window"))
        verify(title.truncated)
        verify(title.width <= 300)
        verify(labels.find(label => label.text.startsWith("A desktop")).truncated)
    }
}
