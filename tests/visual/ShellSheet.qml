import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Services
import Orla.Shell
import Orla.Switcher

// The bar, the dock, the clock and the menu of applications as on the screen, with invented contents and over a plain
// background, like the page that make_shell_reference.py draws.
Rectangle {
    id: root

    required property screenLayout metrics
    required property var entries
    required property var desktops
    required property list<appEntry> favorites
    required property list<appEntry> applications
    property bool launcherOpen: false
    // One of the parts about windows: "layouts", "menu", "offer", "switcher", "overview" or "empty". Or of the quick panel:
    // "quick", "sound", "wifi", "bt", "meter" or "power", which is "quick" of a computer with a battery. Or of the notices: "cal" or "cards".
    property string part: ""
    property date now
    required property windowInfo target
    // Of the menu of a window, { label, symbol, keys }, and of the offer, { id, title, entry }.
    required property var menuItems
    required property var offered
    required property var switched
    // Of the overview, as OverviewScreen has them.
    property var small: []
    property var places: []
    property rect room
    property size miniature
    property int windowsTop
    readonly property bool overviewOpen: part === "overview" || part === "empty"
    readonly property bool quickOpen: ["quick", "sound", "wifi", "bt", "power"].includes(part)
    readonly property bool calendarOpen: part === "cal"
    // What the bell says. The prototype marks as read what it draws in the list as read.
    readonly property int unread: calendarOpen || part === "cards" ? Notices.unread : 0

    function rectOf(item) {
        const place = item.mapToItem(root, 0, 0)
        return [place.x, place.y, item.width, item.height]
    }
    // Those of a type below an item, in their order.
    function all(item, matches) {
        const found = []
        for (const child of item.children) {
            if (!child.visible) {
                continue
            }
            if (matches(child)) {
                found.push(rectOf(child))
            }
            found.push(...all(child, matches))
        }
        return found
    }
    // The pictures of the desktops are drawn from items that are not visible themselves.
    function marks(item) {
        const found = []
        for (const child of item.children) {
            found.push(...(child.modelData?.iconSize ? [rectOf(child)] : []), ...marks(child))
        }
        return found
    }
    function measure() {
        placeQuick()
        const areas = bar.visible ? bar.areas.map(area => [area.x, bar.y + area.y, area.width, area.height]) : []
        return {
            areas: areas,
            pages: all(root, item => item instanceof PageButton),
            dock: [[dock.area.x, dock.y + dock.area.y, dock.area.width, dock.area.height]],
            items: all(dock, item => item instanceof DockItem),
            widget: widgets.areas.map(area => [area.x, area.y, area.width, area.height]),
            launcher: launcherOpen ? [rectOf(launcher)] : [],
            applications: all(part === "offer" ? offer : launcher, item => item instanceof LauncherItem),
            panel: part === "layouts" ? [rectOf(layouts)] : quickOpen ? [rectOf(quick)] : calendarOpen ? [rectOf(calendar)] : [],
            bells: all(bar, item => item instanceof Icon && item.name === "bell"),
            badges: all(root, item => item instanceof Badge),
            gears: all(metrics.joined ? dock : bar, item => item instanceof T.AbstractButton && item.symbol === "gear"),
            times: [rectOf(metrics.joined ? dock.calendarButton : bar.calendarButton)],
            cards: all(cards, item => item instanceof NoticeCard).reverse(),
            rows: all(calendar, item => item instanceof NoticeRow),
            openCalendar: all(calendar, item => item instanceof Button),
            days: all(calendar, item => item.modelData?.inMonth !== undefined && item instanceof T.AbstractButton),
            states: all(root, item => item instanceof StateButton),
            quickTiles: all(quick, item => item instanceof QuickTile),
            quickRows: all(quick, item => item instanceof QuickRow),
            // As high as they are drawn.
            sliders: all(quick, item => item instanceof LevelSlider)
                .map(([x, y, width, height]) => [x, y + (height - Theme.sliderHeight) / 2, width, Theme.sliderHeight]),
            meter: part === "meter" ? [rectOf(meter)] : [],
            layouts: all(layouts, item => typeof item.modelData?.[0] === "object"),
            zones: all(layouts, item => typeof item.modelData?.[0] === "number"),
            options: all(layouts, item => item instanceof SideItem),
            panelPages: all(layouts, item => item instanceof PageButton),
            menu: part === "menu" ? [rectOf(menu)] : [],
            menuItems: all(menu, item => item instanceof MenuItemButton),
            offer: part === "offer" ? [rectOf(offer)] : [],
            switcher: part === "switcher" ? [rectOf(switcher)] : [],
            switched: all(switcher, item => item.marked !== undefined && item.caption !== undefined),
            cells: all(overview, item => item instanceof OverviewCell),
            titles: all(overview, item => item instanceof Row && item.parent.parent instanceof OverviewCell),
            desktops: all(overview, item => item.parent instanceof OverviewDesktop && item === item.parent.button),
            marks: marks(overview),
            names: all(overview, item => item instanceof T.AbstractButton && item.parent instanceof OverviewDesktop
                && !(item instanceof RoundButton) && item !== item.parent.button),
            add: all(overview, item => item instanceof T.AbstractButton && item.text === "Nova área"),
            tools: overviewOpen ? [overview.areas[0]].map(area => [area.x, area.y, area.width, area.height]) : [],
            tool: all(overview, item => item instanceof BarButton)
        }
    }

    // As the window of the menus does before it opens.
    onPartChanged: {
        menu.layOut()
        quick.page = ["sound", "wifi", "bt"].includes(part) ? part : ""
        placeQuick()
    }
    // After the button has its own place.
    function placeQuick() {
        if (quickOpen || calendarOpen) {
            const surface = metrics.joined ? dock : bar
            const button = quickOpen ? surface.stateButton : surface.calendarButton
            const at = button.mapToItem(root, 0, 0)
            place.anchor = Qt.rect(at.x, at.y, button.width, button.height)
        }
    }

    // --wall0 of the page.
    color: "#0f3038"

    // Under the shadow of the bar, as on the screen.
    WidgetsContent {
        id: widgets

        visible: root.part === ""
        anchors.fill: parent
        metrics: root.metrics
        time: "09:41"
        weekday: "Terça-feira"
        date: "22 de dezembro de 2026"
    }
    Rectangle {
        anchors.fill: parent
        visible: root.overviewOpen
        color: Theme.overviewVeil
    }
    OverviewContent {
        id: overview

        anchors.fill: parent
        visible: root.overviewOpen
        windows: root.small
        windowCount: root.part === "empty" ? 0 : 3
        desktops: root.places
        room: root.room
        miniature: root.miniature
        windowsTop: root.windowsTop
        drag: OverviewDrag {}
        output: ""
    }
    BarContent {
        id: bar

        anchors.fill: parent
        visible: !root.metrics.joined
        metrics: root.metrics
        battery: root.part === "power" ? 86 : -1
        desktops: root.desktops
        desktopCount: 2
        currentDesktop: "1"
        applicationName: ""
        stateSymbols: ["wifi", "vol"]
        quickOpen: root.quickOpen
        calendarOpen: root.calendarOpen
        unread: root.unread
        overviewOpen: root.overviewOpen
        time: "09:41"
        date: "ter, 22 de dez"
    }
    DockContent {
        id: dock

        anchors.fill: parent
        metrics: root.metrics
        entries: root.entries
        desktops: root.desktops
        desktopCount: 2
        currentDesktop: "1"
        stateSymbols: ["wifi", "vol"]
        quickOpen: root.quickOpen
        calendarOpen: root.calendarOpen
        unread: root.unread
        time: "09:41"
        date: "22/12"
    }
    PanelPlace {
        id: place

        screen: Qt.size(root.width, root.height)
        side: root.metrics.vertical && root.metrics.joined ? root.metrics.dockPosition : ""
        inset: dock.panelInset
        width: (root.quickOpen ? quick : calendar).width
        height: (root.quickOpen ? quick : calendar).height
    }
    QuickContent {
        id: quick

        x: place.x
        y: place.y
        width: implicitWidth
        height: implicitHeight
        maximumWidth: place.maximumWidth
        maximumHeight: place.maximumHeight
        visible: root.quickOpen
        brightness: 100
        styleName: "Personalizado"
    }
    CalendarContent {
        id: calendar

        x: place.x
        y: place.y
        width: implicitWidth
        height: implicitHeight
        maximumWidth: place.maximumWidth
        maximumHeight: place.maximumHeight
        visible: root.calendarOpen
        now: root.now
    }
    NoticeCards {
        id: cards

        anchors.fill: parent
        visible: root.part === "cards"
        metrics: root.metrics
        screenWidth: root.width
    }
    MeterContent {
        id: meter

        x: (root.width - width) / 2
        y: root.height - height - root.metrics.insetBottom - Theme.messageGap
        visible: root.part === "meter"
        symbol: "vol"
        text: "Alto-falantes (simulados)"
        value: 60
    }
    LayoutsContent {
        id: layouts

        x: 800
        y: 220
        width: implicitWidth
        height: implicitHeight
        visible: root.part === "layouts"
        target: root.target
        desktops: root.desktops
    }
    MenuContent {
        id: menu

        x: 400
        y: 200
        width: implicitWidth
        height: implicitHeight
        visible: root.part === "menu"
        items: root.menuItems
    }
    OfferContent {
        id: offer

        x: 724
        y: 51
        width: 708
        height: 763
        visible: root.part === "offer"
        windows: root.offered
    }
    SwitcherContent {
        id: switcher

        x: (root.width - width) / 2
        y: root.height * Theme.switcherTop - height / 2
        width: implicitWidth
        height: implicitHeight
        visible: root.part === "switcher"
        widest: root.width - 2 * Theme.switcherMargin
        windows: root.switched
        currentIndex: 1
    }
    Rectangle {
        anchors.fill: parent
        visible: root.launcherOpen
        color: Theme.veil

        LauncherContent {
            id: launcher

            x: (root.width - width) / 2
            y: 52 + (root.height - 52 - 12 - height) / 2
            width: implicitWidth
            height: implicitHeight
            favorites: root.favorites
            applications: root.applications
        }
    }
}
