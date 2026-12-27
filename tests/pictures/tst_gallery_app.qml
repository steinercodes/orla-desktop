import QtQuick
import QtQuick.Templates as T
import QtTest
import Orla
import Orla.App
import Orla.Files
import Orla.GalleryApp
import Orla.Settings

// Spec 0033: the window of the gallery over pictures that are only of this test, beside of the prototype, by keyboard,
// with the pointer, and as an assistive program reads it. What needs a compositor is in tests/shell/test_gallery.py.
TestCase {
    id: suite

    property var app: null
    // What is not where the prototype has it.
    property var different: []
    readonly property string longName: "Uma fotografia com um nome bem comprido, que não cabe na miniatura"

    name: "Gallery"
    when: windowShown
    width: 200
    height: 200
    visible: true

    Component { id: windowType; Main {} }

    function initTestCase() {
        app = windowType.createObject(null)
        verify(app)
        app.requestActivate()
        tryCompare(app, "active", true)
        // Until the first search ends, which may be before the window is active.
        tryVerify(() => !Pictures.loading && Pictures.all > 0)
    }
    function cleanupTestCase() {
        app.destroy()
    }
    function init() {
        // The others are about a picture that is damaged, or that has just gone.
        failOnWarning(/^(?!An error occurred during write|.*QML Image: There is no picture of it|Corrupt JPEG data|JPEG datastream contains no image)/)
        Appearance.motion = false
        Appearance.theme = "light"
        GalleryPreferences.size = 196
        resize(920, 610)
        back()
        chooseAlbum("Todas")
        list().select(0)
        one(PictureGrid).show()
        settle()
    }
    function cleanup() {
        Appearance.textScale = 100
        while (overlay(MenuContent) !== undefined) {
            keyClick(Qt.Key_Escape)
            wait(20)
        }
        back()
        tryVerify(() => !FileOperations.busy)
        for (const picture of [url("Praia 10"), Albums.wallpapers[0].url, Albums.wallpapers[1].url]) {
            Pictures.setFavorite(picture, false)
        }
        for (const name of disk.names("Imagens")) {
            if (!["Praia 9.png", "Praia 10.png", longName + ".png"].includes(name)) {
                disk.remove("Imagens/" + name)
            }
        }
        tryCompare(Pictures, "own", 3)
        clearMessage()
    }

    function url(name) {
        return disk.url(`Imagens/${name}.png`)
    }
    function resize(width, height) {
        app.width = width - 2 * Theme.frameSide
        app.height = height - Theme.frameTop - Theme.frameSide
        tryCompare(app.contentItem, "width", app.width)
        settle()
    }
    function settle() {
        waitForPolish(app)
        wait(0)
        waitForPolish(app)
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
    function all(type) {
        return descendants(app.contentItem, item => item instanceof type)
    }
    function one(type) {
        const found = all(type)
        compare(found.length, 1, `only one ${type}`)
        return found[0]
    }
    function overlay(type) {
        const found = all(type)
        return found[found.length - 1]
    }
    function button(text) {
        const found = descendants(app.contentItem, item => item.text === text && item.clicked !== undefined && !(item instanceof PictureCell))
        verify(found.length > 0, `there is no "${text}"`)
        return found[0]
    }
    function cells() {
        const at = item => item.mapToItem(app.contentItem, 0, 0)
        return all(PictureCell).sort((a, b) => at(a).y - at(b).y || at(a).x - at(b).x)
    }
    function cell(name) {
        const found = cells().find(one => one.text === name)
        verify(found, `there is no "${name}" among ${cells().map(one => one.text)}`)
        return found
    }
    function list() {
        return one(PictureGrid).pictures
    }
    function names() {
        const pictures = app.seen
        return Array.from({ length: pictures.count }, (_, row) => Albums.nameOf(pictures.entry(row)))
    }
    function view() {
        return one(PictureView)
    }
    function stage() {
        return one(PictureStage)
    }
    function chooseAlbum(name) {
        mouseClick(all(SideItem)[["Todas", "Favoritas", "Papéis de parede", "Importadas"].indexOf(name)])
        settle()
    }
    function back() {
        if (app.viewing) {
            keyClick(Qt.Key_Escape)
        }
        verify(!app.viewing)
        settle()
    }
    function openPicture(name) {
        const pictures = list()
        const row = names().indexOf(name)
        verify(row >= 0, `there is no "${name}" among ${names()}`)
        pictures.select(row)
        one(PictureGrid).show()
        settle()
        mouseClick(cell(name))
        verify(app.viewing)
        shown(name)
    }
    function shown(name) {
        compare(Albums.nameOf(view().entry), name)
        tryVerify(() => stage().ready || stage().failed, 5000)
        settle()
    }
    function message() {
        const card = overlay(AppMessage)
        return card ? descendants(card, item => item instanceof Label)[0].text : ""
    }
    function clearMessage() {
        const card = overlay(AppMessage)
        if (card) {
            card.visible = false
        }
    }
    function menuNames() {
        const menu = overlay(MenuContent)
        verify(menu, `no menu, and the keyboard is at ${app.activeFocusItem}`)
        return descendants(menu, item => item instanceof MenuItemButton)
    }
    function pick(text) {
        const found = menuNames().find(item => item.text === text)
        verify(found, `no "${text}" in ${menuNames().map(item => item.text)}`)
        mouseClick(found)
        tryVerify(() => overlay(MenuContent) === undefined)
    }
    // From the corner of the window, as the prototype was measured.
    function place(item) {
        const at = item.mapToItem(app.contentItem, 0, 0)
        return [at.x + Theme.frameSide, at.y + Theme.frameTop, item.width, item.height]
    }
    function words(label) {
        const at = place(label)
        const free = label.width - label.drawnWidth
        const left = label.horizontalAlignment === Text.AlignHCenter ? free / 2 : label.horizontalAlignment === Text.AlignRight ? free : 0
        return [at[0] + left, at[1], label.drawnWidth, at[3]]
    }
    function check(found, wanted, what, parts = [0, 1, 2, 3], most = 1) {
        if (!wanted || parts.some(part => Math.abs(found[part] - wanted[part]) > most)) {
            different.push(`${what}: ${found.map(one => one.toFixed(2))} and not ${wanted}`)
        }
    }
    // The size, the weight and the color of a text, and where it is.
    function checkLine(place, text, wanted, what) {
        const label = descendants(place, item => item instanceof Label && item.text === text)[0]
        if (!label) {
            different.push(`${what}: there is no "${text}"`)
            return
        }
        const found = words(label)
        const at = wanted[1]
        check([found[0], found[1] + found[3] / 2, found[2]], [at[0], at[1] + at[3] / 2, at[2]], what, [0, 1, 2])
        if (Math.abs(label.size - wanted[2]) > .1 || String(label.weight) !== wanted[3]) {
            different.push(`${what}: ${label.size}/${label.weight} and not ${wanted[2]}/${wanted[3]}`)
        }
        checkColor(label.color, wanted[4], what)
    }
    // On the glass of the frame, the quiet texts have more contrast than in the prototype (spec 0015).
    function onGlass(line) {
        return [...line.slice(0, 4), String(Theme.frameInk3).replace(/^#(..)(..)(..)$/, (_, ...parts) => `rgb(${parts.slice(0, 3).map(part => parseInt(part, 16)).join(", ")})`)]
    }
    function checkColor(found, wanted, what) {
        const [r, g, b] = wanted.match(/[\d.]+/g).map(Number)
        if ([found.r * 255 - r, found.g * 255 - g, found.b * 255 - b].some(part => Math.abs(part) > 1.5)) {
            different.push(`${what}: ${found} and not ${wanted}`)
        }
    }

    // R1: every part is where the prototype has it.
    function test_design_data() {
        return [
            { tag: "grid" }, { tag: "gridSmall" }, { tag: "gridWide" }, { tag: "gridLarge", size: 300 }, { tag: "gridTiny", size: 130 },
            { tag: "favorites" }, { tag: "none", free: true }, { tag: "noneOwn", free: true },
            { tag: "view", open: "Orla de dia" }, { tag: "viewSmall", open: "Orla de dia" }, { tag: "viewWide", open: "Orla de dia" },
            { tag: "viewFavorite", open: "Praia 10" }, { tag: "viewLast", open: "last" }
        ]
    }
    function test_design(data) {
        const wanted = prototype[data.tag]
        different = []
        if (data.free) {
            disk.rename("Imagens", "Guardadas")
            disk.makeFolder("Imagens")
            Pictures.look()
            tryCompare(Pictures, "own", 0)
        } else {
            Pictures.setFavorite(url("Praia 10"), true)
        }
        resize(wanted.window[2], wanted.window[3])
        GalleryPreferences.size = data.size ?? 196
        settle()
        if (data.open) {
            openPicture(data.open === "last" ? longName : data.open)
        } else {
            chooseAlbum(wanted.title)
            list().select(0)
            one(PictureGrid).show()
            settle()
        }
        const sheet = place(one(ContentSheet))
        check(sheet, wanted.sheet, "sheet")
        checkColor(one(ContentSheet).ground, wanted.sheetColor, "color of the sheet")
        for (const [text, area] of wanted.buttons) {
            const found = descendants(one(ContentSheet), item => item.text === text && item.clicked !== undefined)
            compare(found.length, area ? 1 : 0, text)
            if (area && text === "Ajustar à janela") {
                // As high as the others, so that a finger finds it.
                check(place(found[0]), [area[0], wanted.buttons[0][1][1], area[2], wanted.buttons[0][1][3]], text)
            } else if (area) {
                check(place(found[0]), area, text)
            }
        }
        if (data.open) {
            checkView(wanted)
        } else {
            checkGrid(wanted)
        }
        if (data.free) {
            disk.remove("Imagens")
            disk.rename("Guardadas", "Imagens")
            Pictures.look()
            tryCompare(Pictures, "own", 3)
        }
        compare(different.join("\n"), "")
    }
    // How much of a long name there is depends on each letter, so only where it begins counts.
    function asCut(place, name) {
        const label = descendants(place, item => item instanceof Label)[0]
        return label.truncated ? [name[0], [name[1][0], name[1][1], words(label)[2], name[1][3]], ...name.slice(2)] : name
    }
    function checkGrid(wanted) {
        const side = place(one(AlbumSide))
        check([side[0] + side[2]], [wanted.side[0] + wanted.side[2]], "end of the side", [0])
        checkLine(one(PictureGrid), wanted.head[0], wanted.head, "title")
        all(SideItem).forEach((item, index) => {
            const [area, name, , count] = wanted.albums[index]
            check(place(item), area, item.text)
            if (name) {
                checkLine(item, name[0], name, name[0])
                checkLine(item, count[0], onGlass(count), `count of ${name[0]}`)
            }
        })
        if (wanted.caption) {
            checkLine(one(AlbumSide), "Álbuns", onGlass(wanted.caption), "caption")
        }
        const sliders = all(Slider)
        compare(sliders.length, wanted.slider ? 1 : 0)
        if (wanted.slider) {
            check(place(sliders[0]), wanted.slider, "slider", [0, 2])
            check([place(sliders[0])[1] + sliders[0].height / 2], [wanted.slider[1] + wanted.slider[3] / 2], "middle of the slider", [0])
        }
        // The ones that are not seen are not made.
        const found = cells()
        verify(found.length >= Math.min(wanted.pictures.length, 2))
        found.forEach(cell => {
            const picture = wanted.pictures.find(one => one.name[0].replace(/\.png$/, "") === cell.text)
            check(place(cell), picture.place, picture.name[0])
            checkLine(cell, cell.text, asCut(cell, picture.name), picture.name[0])
            const box = descendants(cell, item => item instanceof Label)[0].parent
            check(place(box), picture.box, `name of ${picture.name[0]}`)
            const star = descendants(cell, item => item instanceof Icon && item.name === "star")[0]
            compare(star !== undefined, picture.star !== null, `star of ${picture.name[0]}`)
            if (star) {
                check(place(star.parent), picture.star, "star")
                check(place(star), picture.symbol, "symbol of the star")
            }
        })
        if (wanted.empty) {
            checkLine(one(PictureGrid), wanted.empty[0][0], wanted.empty[0], "empty")
            const second = wanted.empty[1]
            const label = descendants(one(PictureGrid), item => item instanceof Label && item.text === second[0])[0]
            verify(label, second[0])
            check([words(label)[0], words(label)[2]], [second[1][0], second[1][2]], "how to fill it", [0, 1])
            check([words(label)[1] + label.height / 2], [second[1][1] + second[1][3] / 2], "how to fill it", [0])
        }
    }
    function checkView(wanted) {
        const picture = view()
        checkLine(picture, Albums.nameOf(picture.entry), asCut(picture, wanted.name), "name")
        for (const [line, what] of [[wanted.position, "position"], [wanted.zoom, "zoom"]]) {
            if (line && wanted.name[1][2] <= 300) {
                checkLine(picture, line[0], line, what)
            }
        }
        check(place(stage()), wanted.stage, "stage")
        check(place(button("Imagem anterior")), wanted.arrows[0], "arrow back")
        check(place(button("Próxima imagem")), wanted.arrows[1], "arrow forward")
        check(place(one(PictureStrip)), wanted.strip, "strip")
        const items = descendants(one(PictureStrip), item => item instanceof T.AbstractButton).sort((a, b) => a.x - b.x)
        if (picture.row === 5 && wanted.window[2] > 900) {
            items.forEach(item => check(place(item), wanted.thumbnails[item.index][0], `thumbnail ${item.index}`))
        }
        verify(items.some(item => item.index === picture.row))
        const [current] = items.filter(item => item.index === picture.row)
        compare(current.contentItem.opacity, 1)
        verify(items.filter(item => item !== current).every(item => Math.abs(item.contentItem.opacity - .55) < .001))
    }

    // R9: one stop for the Tab key, and the arrows go from a picture to the next.
    function test_gridByKeyboard() {
        const grid = one(PictureGrid)
        grid.takeKeyboard(Qt.TabFocusReason)
        const at = () => names()[list().current]
        keyClick(Qt.Key_Home)
        compare(at(), "Corrente à noite")
        const ring = () => descendants(grid, item => item instanceof FocusRing && item.byKeyboard && item.focused)
        compare(ring().length, 1)
        keyClick(Qt.Key_Right)
        compare(at(), "Corrente de dia")
        keyClick(Qt.Key_Down)
        compare(at(), names()[4])
        keyClick(Qt.Key_Up)
        keyClick(Qt.Key_Up)
        compare(list().current, 1) // It stays in its column.
        keyClick(Qt.Key_End)
        compare(at(), longName)
        // The ones above go behind the bar, and not over it.
        const bar = one(Slider).parent
        const seen = grabImage(app.contentItem)
        for (let x = 20; x < bar.width; x += 40) {
            const at = bar.mapToItem(app.contentItem, x, 3)
            verify(Qt.colorEqual(seen.pixel(at.x, at.y), String(Theme.sheet)), `something is over the bar at ${x}`)
        }
        // It is in sight.
        const last = place(cell(longName))
        verify(last[1] + last[3] <= app.height + Theme.frameTop)
        keyClick(Qt.Key_Down)
        compare(at(), longName)
        keyClick(Qt.Key_PageUp)
        verify(list().current < 12 && list().current % 3 === 0)
        keyClick(Qt.Key_End)
        // From the last whole line to the one that has only one.
        keyClick(Qt.Key_Up)
        keyClick(Qt.Key_Right)
        compare(list().current, 10)
        keyClick(Qt.Key_Down)
        compare(list().current, 12)
        for (const key of [Qt.Key_Return, Qt.Key_Space]) {
            keyClick(key)
            verify(app.viewing)
            shown(longName)
            keyClick(Qt.Key_Escape)
            verify(!app.viewing)
            compare(at(), longName)
            compare(ring().length, 1)
        }
        // With the pointer there is no ring.
        mouseClick(cell(longName))
        verify(app.viewing)
        mouseClick(button("Voltar às imagens"))
        verify(!app.viewing)
        compare(ring().length, 0)

        const stops = []
        for (let count = 0; count < 12; ++count) {
            keyClick(Qt.Key_Tab)
            const item = app.activeFocusItem
            verify(item && item.visible && item.width > 0, `the focus is lost after ${stops}`)
            const name = reader.read(item).name
            verify(name, `something without a name after ${stops}`)
            if (stops.includes(name)) {
                break
            }
            stops.push(name)
        }
        compare(stops, ["Todas", "Tamanho das miniaturas", "Importar", "Abrir " + longName])
    }
    function test_albumsByKeyboard() {
        all(SideItem)[0].forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Down)
        keyClick(Qt.Key_Down)
        compare(app.activeFocusItem.text, "Papéis de parede")
        keyClick(Qt.Key_Space)
        compare(list().album, "wallpapers")
        compare(list().count, 10)
        compare(reader.read(one(AlbumSide).children[0]).role, "List")
        verify(reader.read(all(SideItem)[2]).selected || reader.read(all(SideItem)[2]).checked)
        // Another album begins at its beginning.
        one(PictureGrid).takeKeyboard(Qt.TabFocusReason)
        keyClick(Qt.Key_End)
        compare(list().current, 9)
        chooseAlbum("Todas")
        compare(list().current, -1)
        compare(place(cells()[0])[1], 107)
        one(PictureGrid).takeKeyboard(Qt.TabFocusReason)
        compare(list().current, 0)
    }
    function test_size() {
        const slider = one(Slider)
        slider.forceActiveFocus(Qt.TabFocusReason)
        const before = cells()[0].width
        for (let i = 0; i < 40; ++i) {
            keyClick(Qt.Key_Right)
        }
        verify(GalleryPreferences.size > 196)
        for (let i = 0; i < 400; ++i) {
            keyClick(Qt.Key_Left)
        }
        compare(GalleryPreferences.size, 130)
        settle()
        verify(cells()[0].width < before)
        compare(reader.read(slider).name, "Tamanho das miniaturas")
    }

    // R10: the strip is there only with the view, and reads only what it shows.
    function test_strip() {
        openPicture(names()[0])
        const strip = one(PictureStrip)
        const items = () => descendants(strip, item => item instanceof T.AbstractButton)
        verify(items().length > 0)
        back()
        one(PictureGrid).takeKeyboard(Qt.TabFocusReason)
        keyClick(Qt.Key_End)
        settle()
        compare(items().length, 0)
        Appearance.motion = true
        keyClick(Qt.Key_Return)
        settle()
        const last = app.seen.count - 1
        const current = () => items().find(item => item.isCurrent)
        verify(items().length > 0)
        compare(current().index, last)
        // From one end to the other at once, and to the next one with motion. It is always in sight.
        const inSight = () => {
            const x = current().mapToItem(strip, 0, 0).x
            return x >= 0 && x + current().width <= strip.width
        }
        verify(inSight())
        keyClick(Qt.Key_Home)
        compare(current()?.index, 0)
        verify(inSight())
        for (let row = 1; row <= last; ++row) {
            keyClick(Qt.Key_Right)
            compare(app.seen.current, row)
        }
        tryVerify(() => current()?.index === last && inSight())
        back()
        settle()
        compare(items().length, 0)
        Appearance.motion = false
    }

    // R4: from one picture to the other, and nearer and turned.
    function test_view() {
        openPicture("Orla de dia")
        const picture = view()
        const count = picture.pictures.count
        verify(descendants(picture, item => item instanceof Label).some(label => label.text === `6 de ${count}`))
        compare(app.title, "Orla de dia")
        keyClick(Qt.Key_Right)
        shown(names()[6])
        mouseClick(button("Imagem anterior"))
        shown("Orla de dia")
        keyClick(Qt.Key_Home)
        shown("Corrente à noite")
        keyClick(Qt.Key_Left)
        shown(longName)
        keyClick(Qt.Key_Right)
        shown("Corrente à noite")
        keyClick(Qt.Key_End)
        compare(picture.row, count - 1)
        const [first] = descendants(one(PictureStrip), item => item instanceof T.AbstractButton && item.index === count - 2)
        verify(first)
        mouseClick(first)
        compare(picture.row, count - 2)
    }
    function test_zoom() {
        openPicture("Orla de dia")
        const place = stage()
        const seen = () => descendants(view(), item => item instanceof Label).find(label => label.text.endsWith("%")).text
        verify(!button("Afastar").enabled)
        mouseClick(button("Aproximar"))
        compare(seen(), "140%")
        keyClick(Qt.Key_Plus)
        compare(seen(), "196%")
        keyClick(Qt.Key_Minus)
        compare(seen(), "140%")
        mouseClick(button("Ajustar à janela"))
        compare(seen(), "100%")
        for (let i = 0; i < 12; ++i) {
            keyClick(Qt.Key_Equal)
        }
        compare(seen(), "800%")
        verify(!button("Aproximar").enabled)
        keyClick(Qt.Key_0)
        compare(place.zoom, 1)

        // At the pointer: what is under it stays under it.
        const x = place.width / 2 + 100, y = place.height / 2 - 60
        const under = () => [(100 - place.moved.x) / place.zoom, (-60 - place.moved.y) / place.zoom]
        const before = under()
        mouseWheel(place, x, y, 0, 120)
        fuzzyCompare(place.zoom, 1.16, .001)
        mouseWheel(place, x, y, 0, -120)
        mouseWheel(place, x, y, 0, 720)
        compare(under().map(value => Math.round(value)), before.map(value => Math.round(value)))
        mouseWheel(place, x, y, 0, -1200)
        compare(place.zoom, 1)
        compare(place.moved, Qt.point(0, 0))
        mouseDoubleClickSequence(place, x, y)
        fuzzyCompare(place.zoom, 2.6, .001)
        // Dragged, but never out of sight.
        mousePress(place, 300, 200)
        mouseMove(place, 320, 210)
        mouseMove(place, 9000, 9000)
        mouseRelease(place, 9000, 9000)
        const mostX = (place.whole.width * place.fitting * place.zoom - place.width) / 2
        const mostY = (place.whole.height * place.fitting * place.zoom - place.height) / 2
        fuzzyCompare(place.moved.x, mostX, .5)
        fuzzyCompare(place.moved.y, mostY, .5)
        keyClick(Qt.Key_Right, Qt.ShiftModifier)
        fuzzyCompare(place.moved.x, mostX - 80, .5)
        keyClick(Qt.Key_Down)
        fuzzyCompare(place.moved.y, mostY - 80, .5)
        // More of its pixels are read.
        tryVerify(() => place.whole.width > 1200, 3000)
        // The next one begins whole.
        keyClick(Qt.Key_Right)
        compare(place.zoom, 1)
        compare(place.moved, Qt.point(0, 0))
        mouseDoubleClickSequence(place, x, y)
        mouseDoubleClickSequence(place, x, y)
        compare(place.zoom, 1)
    }
    function test_rotation() {
        disk.copy("Downloads/Larga.jpg", "Imagens/Larga.jpg")
        tryVerify(() => names().includes("Larga"))
        openPicture("Larga")
        const place = stage()
        fuzzyCompare(place.whole.width / place.whole.height, 3, .01)
        fuzzyCompare(place.fitting * place.whole.width, place.width, .5)
        mouseClick(button("Girar"))
        compare(place.turn, 90)
        // It fits on its side too.
        fuzzyCompare(place.fitting * place.whole.width, place.height, .5)
        tryVerify(() => place.whole.width >= place.height)
        for (let i = 0; i < 3; ++i) {
            mouseClick(button("Girar"))
        }
        fuzzyCompare(place.fitting * place.whole.width, place.width, .5)
        // The file stays as it is, and the next picture is not turned.
        mouseClick(button("Girar"))
        keyClick(Qt.Key_Right)
        compare(place.turn, 0)
        keyClick(Qt.Key_Left)
        compare(place.turn, 0)
    }
    function test_orientation() {
        app.openFiles([disk.url("Downloads/De lado.jpg")])
        shown("De lado")
        verify(stage().whole.height > stage().whole.width)
    }
    function test_favorite() {
        openPicture("Praia 10")
        const star = button("Favorita")
        verify(!reader.read(star).checked)
        mouseClick(star)
        verify(reader.read(star).checked)
        verify(Pictures.isFavorite(url("Praia 10")))
        back()
        chooseAlbum("Favoritas")
        compare(names(), ["Praia 10"])
        compare(reader.read(cells()[0].parent).description, "Favorita")
        // Taken out while it is seen: the last one of the album goes back to the pictures.
        openPicture("Praia 10")
        mouseClick(button("Favorita"))
        tryVerify(() => !app.viewing)
        compare(cells().length, 0)
        verify(app.activeFocusItem.visible)
    }
    // R4: it goes on by itself, and a person who takes a step gets the whole time for it.
    function test_slideshow() {
        openPicture("Corrente à noite")
        const picture = view()
        // Going through them by hand does not begin it.
        keyClick(Qt.Key_Right)
        keyClick(Qt.Key_Left)
        wait(Theme.slideshowStep + 500)
        compare(picture.row, 0)
        keyClick(Qt.Key_Space)
        verify(picture.playing)
        verify(button("Apresentação").checked)
        compare(Theme.slideshowStep, 3500)
        wait(2000)
        keyClick(Qt.Key_Right)
        compare(picture.row, 1)
        wait(2000)
        compare(picture.row, 1)
        tryCompare(picture, "row", 2, 3000)
        mouseClick(button("Apresentação"))
        verify(!picture.playing)
        keyClick(Qt.Key_Space)
        keyClick(Qt.Key_Escape)
        verify(!app.viewing && !picture.playing)
    }

    // R4: to the trash, and the next one takes its place.
    function test_trash() {
        disk.copy("Imagens/Praia 9.png", "Imagens/A.png")
        disk.copy("Imagens/Praia 9.png", "Imagens/B.png")
        chooseAlbum("Importadas")
        tryVerify(() => names().length === 5)
        openPicture("A")
        mouseClick(button("Mover para a lixeira"))
        shown("B")
        // That one, and not the one that took its place.
        tryVerify(() => !disk.has("Imagens/A.png"))
        verify(disk.has("Imagens/B.png"))
        tryVerify(() => message() === "Movida para a lixeira")
        keyClick(Qt.Key_Delete)
        shown("Praia 9")
        tryVerify(() => !disk.has("Imagens/B.png"))
        tryCompare(Pictures, "own", 3)
        back()
        // What a menu does is for the picture that it was opened for, also when another one is seen by then.
        disk.copy("Imagens/Praia 9.png", "Imagens/A.png")
        tryVerify(() => names().includes("A"))
        openPicture("A")
        mouseClick(stage(), 200, 200, Qt.RightButton)
        app.seen.select(1)
        pick("Mover para a lixeira")
        tryVerify(() => !disk.has("Imagens/A.png"))
        verify(disk.has("Imagens/Praia 9.png") && disk.has("Imagens/Praia 10.png"))
        shown("Praia 9")
        back()
        // In the grid, by keyboard. The next one has the keyboard.
        disk.copy("Imagens/Praia 9.png", "Imagens/A.png")
        tryVerify(() => names().includes("A"))
        list().select(names().indexOf("A"))
        one(PictureGrid).takeKeyboard(Qt.TabFocusReason)
        keyClick(Qt.Key_Delete)
        compare(names()[list().current], "Praia 9")
        tryVerify(() => !disk.has("Imagens/A.png"))
        // What comes with Orla stays.
        chooseAlbum("Papéis de parede")
        openPicture("Orla de dia")
        verify(!button("Mover para a lixeira").enabled)
        keyClick(Qt.Key_Delete)
        compare(list ? names().length : 0, 10)
        back()
    }
    // One that cannot go comes back.
    function test_trashThatFails() {
        disk.makeFolder("Imagens/Presa")
        disk.copy("Imagens/Praia 9.png", "Imagens/Presa/A.png")
        tryVerify(() => names().includes("A"))
        disk.lock("Imagens/Presa", true)
        openPicture("A")
        keyClick(Qt.Key_Delete)
        verify(!names().includes("A"))
        tryVerify(() => names().includes("A"), 5000)
        verify(message() !== "" && message() !== "Movida para a lixeira", message())
        disk.lock("Imagens/Presa", false)
    }

    // R3: a copy of each one comes into the folder of the pictures. Nothing there is replaced.
    function test_import() {
        const before = disk.read("Imagens/Praia 9.png")
        disk.copy("Imagens/Praia 10.png", "Downloads/Praia 9.png")
        app.bring([disk.url("Downloads/Larga.jpg"), disk.url("Downloads/Praia 9.png"), disk.url("Downloads/Texto.txt")])
        tryVerify(() => message() !== "")
        compare(message(), "2 imagens importadas. “Texto.txt” não é uma imagem que o Orla consiga abrir")
        verify(disk.has("Imagens/Larga.jpg") && disk.has("Downloads/Larga.jpg"))
        compare(disk.read("Imagens/Praia 9.png"), before)
        compare(disk.names("Imagens").length, 5)
        verify(!disk.has("Imagens/Texto.txt"))
        tryCompare(Pictures, "own", 5)
        // They are chosen and in sight.
        tryVerify(() => ["Larga", "Praia 9 (1)", "Praia 9 1"].includes(names()[list().current]), 3000)
        clearMessage()
        app.bring([disk.url("Downloads/Texto.txt")])
        compare(message(), "“Texto.txt” não é uma imagem que o Orla consiga abrir")
        clearMessage()
        app.bring([url("Praia 9")])
        compare(message(), "Já está na Galeria")
        compare(disk.names("Imagens").length, 5)
        disk.remove("Downloads/Praia 9.png")
    }
    function test_importThatFails() {
        disk.copy("Downloads/Larga.jpg", "Downloads/Fechada.jpg")
        disk.close("Downloads/Fechada.jpg", true)
        app.bring([disk.url("Downloads/Fechada.jpg"), disk.url("Downloads/Alta.jpg")])
        tryVerify(() => disk.has("Imagens/Alta.jpg"))
        tryVerify(() => message().startsWith("1 imagem importada. "), 3000, message())
        disk.close("Downloads/Fechada.jpg", false)
        disk.remove("Downloads/Fechada.jpg")
        disk.remove("Imagens/Fechada.jpg")
    }

    // R8: what another program asks for.
    function test_openedFromOutside() {
        app.openFiles([disk.url("Downloads/Larga.jpg")])
        shown("Larga")
        // Around it, the other pictures of its folder.
        tryVerify(() => names().length === 5)
        compare(names(), ["Alta", "De lado", "Larga", "Quebrada", "Viva"])
        compare(view().row, 2)
        keyClick(Qt.Key_Right)
        compare(Albums.nameOf(view().entry), "Quebrada")
        tryVerify(() => stage().failed)
        const told = descendants(stage(), item => item instanceof Label).map(label => label.text)
        compare(told[0], "Esta imagem não pode ser aberta")
        verify(!button("Usar como papel de parede").enabled)
        keyClick(Qt.Key_Right)
        shown("Viva")
        keyClick(Qt.Key_Escape)
        verify(!app.viewing)
        compare(names().length, 13)

        app.openFiles([disk.url("Downloads/Larga.jpg"), url("Praia 9")])
        shown("Larga")
        compare(names(), ["Larga", "Praia 9"])
        // Back at the picture, when an album has it.
        keyClick(Qt.Key_Right)
        keyClick(Qt.Key_Escape)
        compare(names()[list().current], "Praia 9")
        clearMessage()
        app.openFiles([disk.url("Downloads/Nada.jpg")])
        verify(!app.viewing)
        compare(message(), "Esta imagem não está mais lá")
    }
    function test_moving() {
        Appearance.motion = true
        app.openFiles([disk.url("Downloads/Viva.gif")])
        shown("Viva")
        const moving = () => descendants(stage(), item => item instanceof AnimatedImage)
        tryVerify(() => moving().length === 1 && moving()[0].playing)
        tryVerify(() => moving()[0].currentFrame === 1)
        Appearance.motion = false
        tryVerify(() => moving().length === 0)
    }
    // The picture goes away while it is seen.
    function test_outsideChanges() {
        disk.copy("Imagens/Praia 9.png", "Imagens/A.png")
        tryVerify(() => names().includes("A"))
        openPicture("A")
        disk.remove("Imagens/A.png")
        tryVerify(() => Albums.nameOf(view().entry) !== "A")
        verify(app.viewing)
        disk.copy("Imagens/Praia 10.png", "Imagens/0.png")
        const before = Albums.nameOf(view().entry)
        tryVerify(() => names().includes("0"))
        compare(Albums.nameOf(view().entry), before)
    }

    function test_menu() {
        mouseClick(cell("Corrente à noite"), 40, 40, Qt.RightButton)
        compare(menuNames().map(item => item.text), ["Abrir", "Marcar como favorita", "Usar como papel de parede", "Mostrar na pasta", "Mover para a lixeira"])
        verify(!menuNames()[4].enabled && !menuNames()[3].enabled)
        pick("Marcar como favorita")
        verify(Pictures.isFavorite(Albums.wallpapers.find(one => one.name === "Corrente à noite").url))
        one(PictureGrid).takeKeyboard(Qt.TabFocusReason)
        keyClick(Qt.Key_Menu)
        verify(menuNames().some(item => item.text === "Tirar das favoritas"))
        pick("Abrir")
        verify(app.viewing)
        // What the narrow window hides is in the menu too.
        mouseClick(stage(), 200, 200, Qt.RightButton)
        const texts = menuNames().map(item => item.text)
        for (const text of ["Girar", "Apresentação", "Usar como papel de parede", "Tirar das favoritas"]) {
            verify(texts.includes(text), text)
        }
        pick("Girar")
        compare(stage().turn, 90)
        keyClick(Qt.Key_F10, Qt.ShiftModifier)
        pick("Apresentação")
        verify(view().playing)
    }

    // The preference is of the session, which shows it. Without one, only the copy is made.
    function test_wallpaper() {
        const before = Desktop.wallpaper
        openPicture("Dunas à noite")
        mouseClick(button("Usar como papel de parede"))
        compare(Desktop.wallpaper, "dunas")
        compare(message(), "Papel de parede alterado")
        clearMessage()
        keyClick(Qt.Key_End)
        shown(longName)
        mouseClick(button("Usar como papel de parede"))
        tryVerify(() => Desktop.wallpaper.startsWith("own-"))
        compare(message(), "Papel de parede alterado")
        verify(Wallpapers.picture(Desktop.wallpaper, false).toString().endsWith(Desktop.wallpaper + ".jpg"))
        Desktop.wallpaper = before
    }

    function test_reader() {
        const first = reader.read(cells()[0].parent)
        compare(first.role, "Button")
        compare(first.name, "Abrir Corrente à noite")
        for (const part of descendants(app.contentItem, item => (item.clicked !== undefined && !(item instanceof PictureCell)) || item instanceof Slider)) {
            verify(reader.read(part).name !== "", `no name: ${part}`)
        }
        verify(reader.activate(cells()[0].parent))
        verify(app.viewing)
        shown("Corrente à noite")
        compare(reader.read(stage()).role, "Graphic")
        compare(reader.read(stage()).name, "Corrente à noite")
        for (const part of descendants(app.contentItem, item => item.clicked !== undefined)) {
            verify(reader.read(part).name !== "", `no name: ${part}`)
        }
        const seen = []
        for (let count = 0; count < 20; ++count) {
            keyClick(Qt.Key_Tab)
            const name = reader.read(app.activeFocusItem).name
            if (seen.includes(name)) {
                break
            }
            seen.push(name)
        }
        for (const name of ["Voltar às imagens", "Aproximar", "Girar", "Favorita", "Apresentação", "Usar como papel de parede", "Imagem anterior", "Próxima imagem"]) {
            verify(seen.includes(name), `${name} is not in ${seen}`)
        }
        // A button with the keyboard keeps its own keys, and the others are of the view.
        button("Girar").forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Space)
        compare(stage().turn, 90)
        verify(!view().playing)
        keyClick(Qt.Key_Right)
        compare(view().row, 1)
    }

    // Every width that the window can have, with the texts of every size: nothing goes over anything else.
    function test_sizes_data() {
        const result = []
        for (const width of [400, 560, 760, 920, 1900]) {
            for (const scale of [85, 100, 135]) {
                result.push({ tag: `${width} at ${scale}%`, width: width, scale: scale })
            }
        }
        return result
    }
    function test_sizes(data) {
        Appearance.textScale = data.scale
        resize(data.width, 340)
        const apart = (what) => {
            const parts = descendants(one(ContentSheet).children[1].children.length ? one(ContentSheet) : app.contentItem, item => item.width > 0 && (item instanceof Label || item instanceof T.Control)
                && place(item)[1] < 92 && !(item instanceof PictureCell) && !(item.parent instanceof T.Control) && descendantOf(item, what)).map(place).sort((a, b) => a[0] - b[0])
            for (let i = 1; i < parts.length; ++i) {
                const before = parts[i - 1]
                verify(parts[i][0] >= before[0] + before[2] - .5, `${parts[i]} is over ${before}`)
            }
            const last = parts[parts.length - 1]
            verify(last[0] + last[2] <= data.width - Theme.frameSide)
        }
        const descendantOf = (item, what) => {
            for (let one = item.parent; one; one = one.parent) {
                if (one instanceof T.Control || one instanceof PictureCell) {
                    return false
                }
                if (one === what) {
                    return true
                }
            }
            return false
        }
        apart(one(PictureGrid))
        for (const cell of cells()) {
            const at = place(cell)
            verify(at[0] + at[2] <= data.width - Theme.frameSide && at[2] > 100)
            const box = place(descendants(cell, item => item instanceof Label)[0].parent)
            verify(box[0] + box[2] <= at[0] + at[2])
        }
        openPicture(longName)
        apart(view())
        verify(stage().height > 60)
    }
    function test_themes_data() {
        return [{ tag: "dark", theme: "dark" }, { tag: "contrast", theme: "light", contrast: true }, { tag: "dark contrast", theme: "dark", contrast: true }]
    }
    // The view is dark in every one of them.
    function test_themes(data) {
        Appearance.theme = data.theme
        Appearance.highContrast = data.contrast ?? false
        settle()
        compare(Theme.dark, data.theme === "dark")
        openPicture("Orla de dia")
        verify(one(ContentSheet).ground.hslLightness < .15)
        const contrast = (a, b) => {
            const light = color => [color.r, color.g, color.b].map(part => part <= .04045 ? part / 12.92 : Math.pow((part + .055) / 1.055, 2.4)).reduce((sum, part, index) => sum + part * [.2126, .7152, .0722][index], 0)
            const [high, low] = [light(a), light(b)].sort((one, other) => other - one)
            return (high + .05) / (low + .05)
        }
        for (const label of descendants(view(), item => item instanceof Label && item.text !== "")) {
            verify(contrast(label.color, Theme.stageGround) >= 4.5, `${label.text}: ${contrast(label.color, Theme.stageGround)}`)
        }
        verify(contrast(Theme.stageAccent, Theme.stageGround) >= 3)
        Appearance.highContrast = false
        Appearance.theme = "light"
    }
}
