import QtQuick
import QtTest
import Orla
import Orla.Portal

// Spec 0023, R2, R5 and R11: the question and the sharing notice, by keyboard, as an assistive program reads them, and
// with every size of text.
TestCase {
    id: suite

    property ConsentDialog dialog: null

    name: "Portal"
    when: windowShown
    width: 600
    height: 500
    visible: true

    Component { id: dialogType
        ConsentDialog {
            width: implicitWidth
            height: implicitHeight
            maximumHeight: suite.height - 32
            consent: samples.consent
            choices: samples.choices
        }
    }
    Component { id: noticeType; SharingNotice { y: suite.height - height } }
    Component { id: spyType; SignalSpy {} }

    function init() {
        samples.reset()
        Theme.textScale = 100
        Theme.motionRequested = false
    }
    function cleanup() {
        Theme.textScale = 100
        Theme.motionRequested = true
    }

    function show(...kinds) {
        samples.ask(kinds)
        if (kinds.includes("applications")) {
            samples.offer(3)
        }
        dialog = createTemporaryObject(dialogType, suite)
        dialog.begin()
        waitForPolish(suite.Window.window)
        tryVerify(() => button("Cancelar").activeFocus)
    }
    function all(from, matches) {
        let found = []
        for (const child of from.children) {
            if (matches(child)) {
                found.push(child)
            }
            found = found.concat(all(child, matches))
        }
        return found
    }
    function button(text) {
        const [found] = all(dialog, item => item instanceof Button && item.text === text && item.visible)
        verify(found, text)
        return found
    }
    function choice(id) {
        const found = findChild(dialog, "choice:" + id)
        verify(found, id)
        return found
    }
    function focused() {
        return suite.Window.window.activeFocusItem
    }

    function test_enterRightAfterOpeningRefuses() {
        show()
        keyClick(Qt.Key_Return)
        compare(samples.answers, ["rejected"])
    }
    function test_escapeIsNotARefusal() {
        show("monitors", "windows")
        keyClick(Qt.Key_Escape)
        compare(samples.answers, ["dismissed"])
    }
    function test_nothingIsChosenBeforehand() {
        show("monitors")
        compare(dialog.chosen, "")
        verify(!choice("DP-1").checked)
        verify(!button("Compartilhar").enabled)
        mouseClick(button("Compartilhar"))
        compare(samples.answers, [])
    }
    function test_choosesByKeyboardOnly() {
        samples.openWindows(2)
        show("monitors", "windows")
        while (focused() !== choice("DP-1")) {
            keyClick(Qt.Key_Tab)
            verify(focused() !== button("Cancelar"))
        }
        keyClick(Qt.Key_Down)
        compare(focused(), choice("0"))
        keyClick(Qt.Key_Down)
        compare(focused(), choice("1"))
        keyClick(Qt.Key_Up)
        keyClick(Qt.Key_Space)
        compare(dialog.chosen, "0")
        verify(choice("0").checked && !choice("1").checked)
        while (focused() !== button("Compartilhar")) {
            keyClick(Qt.Key_Tab)
        }
        keyClick(Qt.Key_Return)
        compare(samples.answers, ["accepted 0"])
    }
    function test_choosesByMouse() {
        samples.openWindows(1)
        show("monitors", "windows")
        mouseClick(choice("0"))
        mouseClick(choice("DP-1"))
        verify(!choice("0").checked)
        mouseClick(button("Compartilhar"))
        compare(samples.answers, ["accepted DP-1"])
    }
    function test_offersOnlyWhatWasAskedFor() {
        samples.openWindows(1)
        show("windows")
        verify(!choice("DP-1").visible)
        verify(choice("0").visible)
    }
    function test_closedWindowIsNoLongerChosen() {
        samples.openWindows(2)
        show("monitors", "windows")
        mouseClick(choice("1"))
        verify(button("Compartilhar").enabled)
        samples.closeWindow("1")
        // What is not there any more cannot be shown, whatever the button says.
        if (button("Compartilhar").enabled) {
            mouseClick(button("Compartilhar"))
        }
        verify(!samples.answers.includes("accepted 1"), String(samples.answers))
    }
    function test_nextQuestionStartsClean() {
        show("monitors")
        mouseClick(choice("DP-1"))
        samples.ask(["monitors"])
        mouseClick(button("Compartilhar"))
        dialog.begin()
        compare(samples.answers, ["accepted DP-1"])
        compare(dialog.chosen, "")
        verify(button("Cancelar").activeFocus)
        verify(!choice("DP-1").checked)
    }
    function test_applications() {
        show("applications")
        mouseClick(choice("app1"))
        samples.offer(5)
        compare(dialog.chosen, "app1")
        verify(choice("app1").checked)
        mouseClick(button("Compartilhar"))
        compare(samples.answers, ["accepted app1"])
    }
    function test_withoutApplications() {
        show("applications")
        samples.offer(0)
        verify(!all(dialog, item => item instanceof Button && item.visible && item.text === "Compartilhar").length)
        verify(button("Cancelar").visible)
    }
    function test_titlesAreNeverFormatted() {
        samples.openWindows(1)
        show("windows")
        compare(reader.read(choice("0")).name, "<b>Janela</b> 0, app")
        const texts = all(choice("0"), item => item instanceof Text)
        verify(texts.some(text => text.text === "<b>Janela</b> 0"))
        verify(texts.every(text => text.textFormat === Text.PlainText))
    }

    function test_manyWindowsStayInsideTheScreen_data() {
        return [85, 100, 135].map(scale => ({ tag: scale + "%", scale: scale }))
    }
    function test_manyWindowsStayInsideTheScreen(row) {
        Theme.textScale = row.scale
        samples.openWindows(40)
        show("monitors", "windows")
        verify(dialog.height <= suite.height - 32)
        const list = findChild(dialog, "choices")
        verify(list.contentHeight > list.height)
        compare(list.contentY, 0)
        choice("39").forceActiveFocus(Qt.TabFocusReason)
        verify(list.contentY > 0)
        const bottom = choice("39").mapToItem(list, 0, choice("39").height).y
        verify(bottom <= list.height + 0.5, String(bottom))
        for (const text of ["Cancelar", "Compartilhar"]) {
            const end = button(text).mapToItem(dialog, button(text).width, button(text).height)
            verify(end.x <= dialog.width && end.y <= dialog.height, text)
        }
    }
    function test_whatAReaderSays() {
        samples.openWindows(1)
        show("monitors", "windows")
        const read = reader.read(dialog)
        compare(read.role, "Dialog")
        compare(read.name, "“Reuniões” quer mostrar a tela")
        compare(read.description, "Escolha o que será mostrado.")
        const one = reader.read(choice("DP-1"))
        compare([one.role, one.name, one.checkable, one.checked], ["RadioButton", "DP-1, 1440 × 900", true, false])
        verify(reader.activate(choice("DP-1")))
        verify(reader.read(choice("DP-1")).checked)
        compare(reader.read(button("Cancelar")).name, "Cancelar")
    }

    function test_noticeBecomesAMark() {
        const notice = createTemporaryObject(noticeType, suite, { entry: samples.share("Reuniões", "DP-1") })
        const wide = notice.width
        const stop = findChild(notice, "stop")
        const place = stop.mapToItem(suite, 0, 0)
        const read = reader.read(notice)
        compare(read.role, "AlertMessage")
        compare(read.name, "Tela compartilhada. Reuniões vê “DP-1”")
        notice.open = false
        tryCompare(notice, "width", notice.smallest)
        verify(!stop.visible)
        // Under the pointer it opens again, and what is there does not move.
        mouseMove(suite, notice.smallest / 2, suite.height - notice.smallest / 2)
        tryCompare(notice, "width", wide)
        verify(stop.visible)
        compare(stop.mapToItem(suite, 0, 0), place)
        const stops = createTemporaryObject(spyType, suite, { target: notice, signalName: "stopped" })
        mouseClick(stop)
        compare(stops.count, 1)
        mouseMove(suite, suite.width - 1, 1)
        tryCompare(notice, "width", notice.smallest)
    }
    function test_noticeWithLongNames_data() {
        return [85, 100, 135].map(scale => ({ tag: scale + "%", scale: scale }))
    }
    function test_noticeWithLongNames(row) {
        Theme.textScale = row.scale
        const notice = createTemporaryObject(noticeType, suite, { entry: samples.share("Aplicativo ".repeat(20), "Janela ".repeat(30)) })
        waitForPolish(suite.Window.window)
        verify(notice.height < suite.height / 2)
        const stop = findChild(notice, "stop")
        const end = stop.mapToItem(notice, stop.width, stop.height)
        verify(end.x <= notice.width && end.y <= notice.height)
        for (const text of all(notice, item => item instanceof Text && item.visible && item !== stop.contentItem)) {
            const right = text.mapToItem(notice, text.width, 0).x
            verify(text.parent.parent === stop || right <= stop.mapToItem(notice, 0, 0).x || !text.text.startsWith("Aplicativo"))
        }
    }
}
