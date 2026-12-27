pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Services
import Orla.Settings

// The quick panel of design/Main.dc.html. It only has what already works (decision 1A of spec 0012).
FocusScope {
    id: root

    // Of the monitor where it is, or -1 when nothing can change it.
    required property int brightness
    // The name of the style in use.
    required property string styleName
    property real maximumWidth: Theme.quickWidth
    property real maximumHeight: 100000
    // Empty for the first one, "wifi", "bt", "sound" or "background".
    property string page: ""
    // Where the way back leads.
    property Item opener: null
    // For the moment in which a disc leaves, until its row goes away too.
    property disc noDisc
    readonly property QuickPage shownPage: page === "wifi" ? wifiPage : page === "bt" ? bluetoothPage : page === "sound" ? soundPage
        : page === "background" ? backgroundPage : null

    signal brightnessChosen(percent: int)
    // "thing" is a network or a device of that section, or empty.
    signal settingsRequested(section: string, thing: string)
    // The program that plays shows its window.
    signal playerRequested()
    signal lockRequested()
    signal turnOffRequested()
    // Of a program in the background. "from" is where the person is.
    signal programUsed(id: string, from: Item)
    signal programMenuRequested(id: string, from: Item)

    // When it closes. A screen reader hears of each change of the focus, also in a window that is gone.
    function clear() {
        leavePage()
        page = ""
        scroll.contentY = 0
    }
    // When it opens.
    function reset() {
        clear()
        // Tab begins at the first control again.
        scroll.focus = true
    }
    // The search takes energy, and it is only for this page.
    function leavePage() {
        if (page === "bt") {
            Bluetooth.stopSearch()
        }
    }
    function showPage(name, from = null) {
        // Before the control with the focus disappears.
        const reason = (Window.activeFocusItem as T.Control)?.visualFocus ? Qt.TabFocusReason : Qt.OtherFocusReason
        leavePage()
        if (name !== "") {
            opener = from
        }
        page = name
        scroll.contentY = 0
        // What led there may not be there any more.
        const first = shownPage?.first ?? (opener?.visible ? opener : networkTile.control)
        first?.forceActiveFocus(reason)
        if (name === "wifi") {
            Network.scan()
        }
    }
    // Keeps what has the focus in sight.
    function reveal(item) {
        if (!item || !item.visible || scroll.contentHeight <= scroll.height) {
            return
        }
        const top = item.mapToItem(scroll.contentItem, 0, 0).y
        if (top < scroll.contentY) {
            scroll.contentY = Math.max(0, top - Theme.panelPadding)
        } else if (top + item.height > scroll.contentY + scroll.height) {
            scroll.contentY = Math.min(scroll.contentHeight - scroll.height, top + item.height + Theme.panelPadding - scroll.height)
        }
    }

    implicitWidth: Math.min(Theme.quickWidth, maximumWidth)
    implicitHeight: Math.min(scroll.contentHeight, maximumHeight)
    Accessible.role: Accessible.Dialog
    Accessible.name: qsTr("Quick settings")
    Window.onActiveFocusItemChanged: {
        if (activeFocus) {
            reveal(Window.activeFocusItem)
        }
    }

    // A click between two controls does not close it.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
    }
    Glass {
        anchors.fill: parent
        radius: Theme.panelRadius
        density: Theme.panelDensity
    }
    Flickable {
        id: scroll

        anchors.fill: parent
        focus: true
        clip: contentHeight > height
        interactive: contentHeight > height
        boundsBehavior: Flickable.StopAtBounds
        contentHeight: (root.shownPage ?? home).implicitHeight + 2 * Theme.panelPadding
        ScrollBar.vertical: ScrollBar { near: hover.hovered }

        HoverHandler { id: hover }
        Column {
            id: home

            visible: root.page === ""
            x: Theme.panelPadding
            y: Theme.panelPadding
            width: root.width - 2 * x
            spacing: Theme.quickSpacing

            Grid {
                id: tiles

                readonly property real tileWidth: (width - spacing) / columns

                width: parent.width
                columns: 2
                spacing: Theme.quickTileSpacing

                QuickTile {
                    id: networkTile

                    width: tiles.tileWidth
                    // A computer with only a cable has nothing to turn on here.
                    text: Network.hasWifi || !Network.hasCable ? qsTr("Wi-Fi") : qsTr("Wired network")
                    note: NetworkNames.state
                    symbol: Network.hasWifi ? NetworkNames.symbol : Network.hasCable ? "globe" : "wifiOff"
                    on: Network.hasWifi ? Network.enabled : Network.cable === "connected"
                    toggles: Network.hasWifi
                    acts: Network.available
                    hasOptions: Network.hasWifi
                    onClicked: {
                        if (Network.hasWifi) {
                            Network.enabled = !Network.enabled
                        } else {
                            root.settingsRequested("net", "")
                        }
                    }
                    onOptionsRequested: root.showPage("wifi", options)
                }
                QuickTile {
                    id: bluetoothTile

                    width: tiles.tileWidth
                    text: qsTr("Bluetooth")
                    note: BluetoothNames.state
                    symbol: "bt"
                    on: Bluetooth.enabled
                    acts: Bluetooth.available
                    hasOptions: Bluetooth.available
                    onClicked: Bluetooth.enabled = !Bluetooth.enabled
                    onOptionsRequested: root.showPage("bt", options)
                }
                QuickTile {
                    width: tiles.tileWidth
                    text: qsTr("Dark mode")
                    note: Theme.dark ? qsTr("On") : qsTr("Off")
                    symbol: "moon"
                    on: Theme.dark
                    onClicked: Appearance.theme = Theme.dark ? "light" : "dark"
                }
                QuickTile {
                    width: tiles.tileWidth
                    text: qsTr("Do not disturb")
                    note: NoticePreferences.quiet ? qsTr("Notices in silence") : qsTr("Off")
                    symbol: "bellOff"
                    on: NoticePreferences.quiet
                    onClicked: NoticePreferences.quiet = !NoticePreferences.quiet
                }
                QuickTile {
                    width: tiles.tileWidth
                    text: qsTr("Night light")
                    note: NightLight.active ? qsTr("Warm tones") : qsTr("Off", "night light")
                    symbol: "sun"
                    on: NightLight.active
                    onClicked: NightLight.toggle()
                }
                QuickTile {
                    width: tiles.tileWidth
                    text: qsTr("Style")
                    note: root.styleName
                    symbol: "palette"
                    toggles: false
                    onClicked: root.settingsRequested("style", "")
                }
            }
            Rectangle {
                width: parent.width
                height: levels.implicitHeight + 2 * Theme.quickTileVerticalPadding
                radius: Theme.quickTileRadius
                color: Theme.fill

                Column {
                    id: levels

                    readonly property real sliderWidth: width - Theme.quickLevelStart - Theme.quickLevelEnd - 2 * Theme.quickTileGap

                    x: Theme.quickTilePadding
                    y: Theme.quickTileVerticalPadding
                    width: parent.width - 2 * x
                    spacing: Theme.quickLevelGap

                    Item {
                        width: parent.width
                        height: Theme.chevronSize

                        IconButton {
                            // Its symbol is above the one of the brightness.
                            x: (Theme.iconSize - width) / 2
                            anchors.verticalCenter: parent.verticalCenter
                            implicitWidth: Theme.chevronSize
                            implicitHeight: Theme.chevronSize
                            enabled: Sound.output.id !== ""
                            strong: true
                            symbol: SoundNames.volume(Sound.output)
                            text: Sound.muted ? qsTr("Turn the sound on") : qsTr("Mute")
                            onClicked: Sound.muted = !Sound.muted
                        }
                        LevelSlider {
                            visible: Sound.output.id !== ""
                            x: Theme.quickLevelStart + Theme.quickTileGap
                            anchors.verticalCenter: parent.verticalCenter
                            width: levels.sliderWidth
                            label: qsTr("Volume")
                            to: Sound.volumeLimit
                            usual: 100
                            level: Sound.muted ? 0 : Sound.volume
                            onChosen: percent => Sound.volume = percent
                            onSettled: Sound.play("volume")
                        }
                        Label {
                            visible: Sound.output.id === ""
                            x: Theme.quickLevelStart + Theme.quickTileGap
                            anchors.verticalCenter: parent.verticalCenter
                            width: levels.sliderWidth
                            text: Sound.available ? qsTr("No sound output") : qsTr("Sound is not available")
                            color: Theme.ink2
                            elide: Text.ElideRight
                        }
                        IconButton {
                            id: soundOptions

                            x: parent.width - width
                            anchors.verticalCenter: parent.verticalCenter
                            implicitWidth: Theme.chevronSize
                            implicitHeight: Theme.chevronSize
                            symbol: "right"
                            symbolSize: Theme.smallIconSize
                            text: qsTr("Sound options")
                            onClicked: root.showPage("sound", soundOptions)
                        }
                    }
                    Item {
                        visible: root.brightness >= 0
                        width: parent.width
                        height: Theme.sliderHeight

                        Icon {
                            anchors.verticalCenter: parent.verticalCenter
                            name: "sun"
                            iconSize: Theme.iconSize
                            iconColor: Theme.ink
                        }
                        LevelSlider {
                            id: light

                            x: Theme.quickLevelStart + Theme.quickTileGap
                            anchors.verticalCenter: parent.verticalCenter
                            width: levels.sliderWidth
                            label: qsTr("Brightness")
                            from: Brightness.least
                            level: root.brightness
                            onChosen: percent => root.brightnessChosen(percent)
                        }
                        Label {
                            x: parent.width - width
                            anchors.verticalCenter: parent.verticalCenter
                            text: String(Math.round(light.value))
                            size: Theme.f1
                            color: Theme.ink2
                            tabularDigits: true
                            Accessible.ignored: true
                        }
                    }
                }
            }
            MediaTile {
                visible: Media.available
                width: parent.width
                onClicked: root.playerRequested()
            }
            // What only sometimes is there: discs that can be taken out, and programs without a window.
            QuickSection {
                visible: Discs.all.length > 0 || BackgroundPrograms.all.length > 0

                Repeater {
                    model: Discs.all.length

                    QuickRow {
                        required property int index
                        readonly property disc entry: Discs.all[index] ?? root.noDisc

                        width: parent?.width ?? 0
                        text: entry.name
                        note: DiscNames.note(entry)
                        symbol: "disk"
                        on: entry.state === "open"
                        acts: entry.state !== "unknown"
                        locked: entry.state === "locked"
                        busy: entry.step !== ""
                        action: entry.step === "" ? qsTr("Eject") : ""
                        onClicked: Discs.open(entry.id)
                        onActed: Discs.eject(entry.id)
                    }
                }
                QuickRow {
                    id: background

                    visible: BackgroundPrograms.all.length > 0
                    width: parent.width
                    text: qsTr("In the background")
                    note: BackgroundPrograms.all.map(program => program.name).join(", ")
                    symbol: "windows"
                    on: BackgroundPrograms.all.some(program => program.urgent)
                    leads: true
                    onClicked: root.showPage("background", background)
                }
            }
            Item {
                width: parent.width
                height: settings.height + Theme.quickFooterTop

                Label {
                    visible: text !== ""
                    x: Theme.quickFooterStart
                    width: actions.x - x - actions.spacing
                    anchors.verticalCenter: actions.verticalCenter
                    text: PowerNames.battery
                    size: Theme.f1
                    color: Theme.ink2
                    elide: Text.ElideRight
                }
                Row {
                    id: actions

                    x: parent.width - width - Theme.quickFooterEnd
                    y: Theme.quickFooterTop
                    spacing: Theme.quickFooterSpacing

                    IconButton {
                        id: settings

                        symbol: "sliders"
                        text: qsTr("Settings")
                        onClicked: root.settingsRequested("", "")
                    }
                    IconButton {
                        visible: ScreenLock.available
                        symbol: "lock"
                        text: qsTr("Lock")
                        onClicked: root.lockRequested()
                    }
                    IconButton {
                        visible: PowerActions.canTurnOff
                        symbol: "power"
                        text: qsTr("Turn off")
                        onClicked: root.turnOffRequested()
                    }
                }
            }
        }
        WifiPage {
            id: wifiPage

            visible: root.page === "wifi"
            x: Theme.panelPadding
            y: Theme.panelPadding
            width: root.width - 2 * x
            onBackRequested: root.showPage("")
            onSettingsRequested: root.settingsRequested("net", "")
            onDetailsRequested: id => root.settingsRequested("net", id)
        }
        BluetoothPage {
            id: bluetoothPage

            visible: root.page === "bt"
            x: Theme.panelPadding
            y: Theme.panelPadding
            width: root.width - 2 * x
            onBackRequested: root.showPage("")
            onSettingsRequested: root.settingsRequested("bt", "")
            onDetailsRequested: id => root.settingsRequested("bt", id)
        }
        SoundPage {
            id: soundPage

            visible: root.page === "sound"
            x: Theme.panelPadding
            y: Theme.panelPadding
            width: root.width - 2 * x
            onBackRequested: root.showPage("")
            onSettingsRequested: root.settingsRequested("sound", "")
        }
        BackgroundPage {
            id: backgroundPage

            visible: root.page === "background"
            x: Theme.panelPadding
            y: Theme.panelPadding
            width: root.width - 2 * x
            onBackRequested: root.showPage("")
            onSettingsRequested: root.settingsRequested("apps", "")
            onUsed: (id, from) => root.programUsed(id, from)
            onMenuRequested: (id, from) => root.programMenuRequested(id, from)
        }
    }
}
