pragma Singleton
import QtQuick
import QtQuick.Shapes

// Visual values from design/orla-kit.css and design/orla-core.js, compared with them by tests/unit/tst_theme.cpp.
// Preserve the normal-state design; accessibility and capability fallbacks are explicit.
QtObject {
    id: theme

    // Preferences. Legacy preset and accent identifiers are stable data keys.
    property bool dark: false
    property string accentId: "mare"
    // Or "system", "serif" or "mono".
    property string fontId: "onest"
    property color customAccent: "transparent"
    property int glassAmount: 62
    property bool blurAvailable: false
    property bool highContrast: false
    property bool powerSaving: false
    property int textScale: 100
    property int windowRadius: 16
    property bool motionRequested: true
    property bool reducedMotion: false
    // The "stronger focus" preference: a wider ring.
    property bool strongFocus: false

    // Colors: match high-contrast overrides as well as normal reference states.
    readonly property color ink: dark ? "#e9f2f2" : "#10272c"
    readonly property color ink2: highContrast ? (dark ? "#e3eeee" : "#1d343a") : (dark ? "#b5c6c8" : "#3f565b")
    readonly property color ink3: highContrast ? (dark ? "#c8d6d8" : "#34494e") : (dark ? "#8fa4a7" : "#5a6f74")
    readonly property color sheet: dark ? (highContrast ? "#060c0e" : "#111b20") : "#fcfdfd"
    readonly property color raised: dark ? "#1c2b31" : "#ffffff"
    readonly property color sunk: dark ? "#0d161a" : "#f1f6f6"
    readonly property color solidFrame: dark ? "#17242a" : "#e6eeee"
    readonly property color line: highContrast
        ? (dark ? Qt.rgba(225/255,245/255,246/255,.42) : Qt.rgba(16/255,45/255,52/255,.4))
        : (dark ? Qt.rgba(205/255,238/255,240/255,.1) : Qt.rgba(16/255,45/255,52/255,.11))
    readonly property color line2: highContrast
        ? (dark ? Qt.rgba(225/255,245/255,246/255,.64) : Qt.rgba(16/255,45/255,52/255,.62))
        : (dark ? Qt.rgba(205/255,238/255,240/255,.2) : Qt.rgba(16/255,45/255,52/255,.2))
    readonly property color fill: dark ? Qt.rgba(205/255,238/255,240/255,.065) : Qt.rgba(16/255,55/255,64/255,highContrast ? .1 : .055)
    readonly property color fill2: dark ? Qt.rgba(205/255,238/255,240/255,.12) : Qt.rgba(16/255,55/255,64/255,highContrast ? .18 : .1)
    readonly property color danger: dark ? "#ff9a8b" : "#b5372a"
    // Text on a surface painted with "danger": .btn.p.d.
    readonly property color dangerInk: dark ? "#3a0f06" : "#ffffff"
    readonly property color edge: dark ? Qt.rgba(220/255,245/255,247/255,.07) : Qt.rgba(1,1,1,.5)
    readonly property color rim: dark ? Qt.rgba(0,0,0,.5) : Qt.rgba(16/255,45/255,52/255,.1)

    // Accessibility rules of spec 0011, with tones that already exist in the palette.
    // The faintest text on a control that lies on the frame or on a panel: ink3 has only 4.1:1 there.
    readonly property color frameInk3: dark ? ink3 : ink2
    // Outline of a control: at least 3:1 in high contrast.
    readonly property color controlLine: highContrast ? line2 : line
    // Under danger text with the pointer over it: in high contrast fill2 is darker, and would leave only 4.2:1.
    readonly property color dangerFill: highContrast ? fill : fill2
    // The knob of .sw and .rng.
    readonly property color knob: dark ? "#dfeaea" : raised

    readonly property var accents: ({
        mare: { name: qsTr("Tide"), light: "#0b7480", dark: "#5cc6cf", onDark: "#04262b" },
        coral: { name: qsTr("Coral"), light: "#bd4631", dark: "#ff9d88", onDark: "#3a0f06" },
        sol: { name: qsTr("Sun"), light: "#8f6200", dark: "#f0c05a", onDark: "#2f2000" },
        mata: { name: qsTr("Forest"), light: "#2c7549", dark: "#86d09c", onDark: "#07280f" },
        ceu: { name: qsTr("Sky"), light: "#2a66b0", dark: "#8fbcf5", onDark: "#07213f" },
        ameixa: { name: qsTr("Plum"), light: "#86457f", dark: "#dba3d5", onDark: "#340e30" }
    })
    // In the order of the design. An object of QML has its names in alphabetical order.
    readonly property list<string> accentIds: ["mare", "coral", "sol", "mata", "ceu", "ameixa"]
    readonly property var selectedAccent: accents[accentId] || accents.mare
    readonly property var tunedAccent: tuneAccent(customAccent)
    readonly property color accent: accentId === "custom" && customAccent.a > 0
        ? (dark ? tunedAccent.dark : tunedAccent.light)
        : accentColor(accentId)
    // For what is dark in both themes, such as the ground of a picture.
    readonly property color accentOnDark: accentId === "custom" && customAccent.a > 0 ? tunedAccent.dark : selectedAccent.dark
    // Text on a surface painted with "accent". The name cannot start with "on": QML would read it as a signal handler.
    readonly property color accentInk: dark
        ? (accentId === "custom" && customAccent.a > 0 ? tunedAccent.onDark : selectedAccent.onDark)
        : "#ffffff"
    readonly property color selection: Qt.alpha(accent,.15)
    readonly property color selection2: Qt.alpha(accent,.26)

    function accentColor(key) {
        const preset = accents[key] || accents.mare
        return dark ? preset.dark : preset.light
    }

    // Match the prototype's color tuning; contrast must also be tested after rounding.
    function luminance(channels) {
        const linear = channels.map(function(value) {
            return value <= .03928 ? value / 12.92 : Math.pow((value + .055) / 1.055, 2.4)
        })
        return .2126 * linear[0] + .7152 * linear[1] + .0722 * linear[2]
    }

    function quantizedColor(channels) {
        const c = channels.map(function(value) {
            return Math.round(Math.min(1, Math.max(0, value)) * 255) / 255
        })
        return Qt.rgba(c[0],c[1],c[2],1)
    }

    function tuneAccent(color) {
        const source = [color.r, color.g, color.b]
        let light = source.slice()
        let darkTone = source.slice()
        let count = 0
        while (1.05 / (luminance(light) + .05) < 4.6 && count++ < 40)
            light = light.map(function(value) { return value * .95 })
        count = 0
        while ((luminance(darkTone) + .05) / .06 < 7.5 && count++ < 40)
            darkTone = darkTone.map(function(value) { return value + (1 - value) * .07 })
        return {
            light: quantizedColor(light),
            dark: quantizedColor(darkTone),
            onDark: quantizedColor(source.map(function(value) { return value * .16 }))
        }
    }

    // How every shape is drawn. Qt does not draw them again on its own after the graphics card forgot them, which happens
    // when the compositor fails and comes back. A window that lived through it calls the function.
    property int shapeRenderer: Shape.CurveRenderer
    function drawShapesAgain() {
        shapeRenderer = Shape.UnknownRenderer
        shapeRenderer = Shape.CurveRenderer
    }

    // Glass uses actual compositor capability; never make unreadable fake glass.
    readonly property real effectiveGlass: highContrast || powerSaving || !blurAvailable ? 0 : Math.max(0, Math.min(100, glassAmount)) / 100
    readonly property real glassOpacity: 1 - effectiveGlass * (dark ? .42 : .46)
    readonly property int blurRadius: Math.round(effectiveGlass * 40)
    readonly property color frameBase: dark ? (highContrast ? "#0a1114" : "#162227") : "#e8f0f0"
    readonly property color frame: effectiveGlass === 0
        ? (highContrast ? frameBase : solidFrame) : Qt.alpha(frameBase, glassOpacity)
    // calc(var(--glass) + x): menus and panels are less transparent than the bar. Solid whenever the frame is.
    function denserFrame(amount) {
        return effectiveGlass === 0 ? frame : Qt.alpha(frameBase, Math.min(1, glassOpacity + amount))
    }
    readonly property color inactiveFrame: effectiveGlass === 0 ? frame : Qt.alpha(frameBase,.97)

    // Typography in logical pixels. The fonts come with the module and are not installed in the system.
    readonly property FontLoader sansFont: FontLoader { source: Qt.resolvedUrl("fonts/Onest.ttf") }
    readonly property FontLoader monoFont: FontLoader { source: Qt.resolvedUrl("fonts/JetBrainsMono.ttf") }
    // O.FONTS of design/orla-core.js. "system" and "serif" are the ones that the system has for those names.
    readonly property string fontFamily: fontId === "mono" ? monoFontFamily
        : fontId === "serif" ? "serif" : fontId === "system" ? "sans-serif"
        : sansFont.status === FontLoader.Ready ? sansFont.name : "Onest"
    // Whether the weight is only an axis of the font: a name of weight has no effect on a font that came from a file.
    readonly property bool fontHasAxes: fontId === "onest" || fontId === "mono"
    readonly property string monoFontFamily: monoFont.status === FontLoader.Ready ? monoFont.name : "JetBrains Mono"
    readonly property real textFactor: textScale / 100
    readonly property real f0: 11.5 * textFactor
    readonly property real f1: 12.5 * textFactor
    readonly property real f2: 13.5 * textFactor
    readonly property real f3: 15 * textFactor
    readonly property real f4: 19 * textFactor
    readonly property real f5: 26 * textFactor

    // Shape.
    readonly property int sheetRadius: Math.max(0, windowRadius - 5)
    readonly property int titleHeight: 42
    readonly property int controlHeight: 36
    readonly property int islandHeight: 36
    readonly property int islandRadius: 13
    readonly property int dockRadius: 22
    readonly property int buttonRadius: 10
    readonly property int groupRadius: 15
    readonly property int iconSize: 18
    readonly property int smallIconSize: 15
    readonly property int focusWidth: strongFocus ? 3 : 2
    readonly property int focusOffset: 2
    // The smallest area for the pointer (spec 0011), when the drawing is smaller.
    readonly property int minimumTarget: 24

    // Buttons: .btn and .ib.
    readonly property int buttonPadding: 15
    readonly property int buttonGap: 8
    readonly property real buttonPressedScale: .975
    readonly property real disabledOpacity: .45
    readonly property real hoverBrightness: 1.08
    // The primary button under the pointer: .btn.p:hover.
    readonly property color litAccent: brightened(accent)
    readonly property color litDanger: brightened(danger)
    // .btn.kn:hover has brightness(.96).
    readonly property color litSheet: Qt.rgba(sheet.r * .96, sheet.g * .96, sheet.b * .96, sheet.a)
    // brightness() of CSS. Unlike Qt.lighter, it keeps the other channels when one is already at its maximum.
    function brightened(color) {
        return Qt.rgba(Math.min(1, color.r * hoverBrightness), Math.min(1, color.g * hoverBrightness),
            Math.min(1, color.b * hoverBrightness), color.a)
    }
    readonly property int iconButtonSize: 34
    readonly property int iconButtonRadius: 9
    readonly property real iconButtonPressedScale: .93
    readonly property real iconButtonDisabledOpacity: .35

    // Text fields: .inp and .find.
    readonly property int fieldPadding: 12
    readonly property int fieldFocusWidth: 2
    readonly property int searchPadding: 33
    readonly property int searchIconOffset: 10
    // Between a field and the message of a wrong value, in the dialogs of design/Main.dc.html.
    readonly property int fieldMessageGap: 7

    // Something on its way: .spin and [data-spin].
    readonly property int spinnerSize: 18
    readonly property real spinnerWidth: 2.5
    readonly property int spinnerDuration: 800
    readonly property int symbolSpinDuration: 1000

    // Switch: .sw.
    readonly property int switchWidth: 44
    readonly property int switchHeight: 26
    readonly property int switchKnobSize: 20
    readonly property int switchKnobPressedWidth: 23
    readonly property int switchKnobMargin: 3
    readonly property int switchTravel: 18

    // Slider: .rng.
    readonly property int sliderHeight: 22
    readonly property int sliderTrackHeight: 6
    readonly property int sliderKnobSize: 18
    readonly property real sliderPressedScale: 1.12
    // Where the usual values of a slider end, when it goes on after them. Not in the design: spec 0044.
    readonly property int sliderMarkWidth: 2
    readonly property int sliderMarkHeight: 14

    // Segmented choice: .seg.
    readonly property int segmentHeight: 30
    readonly property int segmentPadding: 13
    readonly property int segmentRadius: 8
    readonly property int segmentGap: 7
    readonly property int segmentedPadding: 3
    readonly property int segmentedRadius: 11
    readonly property int segmentedSpacing: 2

    // Button with a list of options: .selb.
    readonly property int selectPadding: 13
    readonly property int selectEndPadding: 9
    // It grows with the text, so that the same options fit.
    readonly property int selectMaximumWidth: Math.round(230 * Math.max(1, textFactor))
    // Between it and its list, which is this wide in design/Ajustes.dc.html.
    readonly property int selectMenuGap: 6
    readonly property int selectMenuWidth: 236

    // Keys: .kbd and .keyb.
    readonly property int keyCapPadding: 6
    readonly property int keyCapVerticalPadding: 4
    readonly property int keyCapRadius: 6
    readonly property int keyButtonHeight: 34
    readonly property int keyButtonRadius: 9
    readonly property int keyButtonPadding: 7
    readonly property int keyButtonVerticalPadding: 5
    readonly property int keyButtonSpacing: 5
    readonly property int recordingPadding: 12
    readonly property int recordingWidth: 2

    // Color to choose: .swatch, with the ring of design/Ajustes.dc.html.
    readonly property int swatchSize: 30
    readonly property real swatchLitScale: 1.1
    readonly property int swatchRingGap: 2
    readonly property int swatchRingWidth: 2
    readonly property int swatchSpacing: 9
    readonly property var anyColor: ["#d9583f", "#e0a52e", "#2c7549", "#2fa3b3", "#2a66b0", "#86457f", "#d9583f"]

    // .scroll asks the browser for a thin bar, and leaves its measures to it.
    readonly property int scrollBarWidth: 6
    readonly property int scrollBarMargin: 2
    readonly property int scrollBarRoom: 10
    readonly property int scrollBarMinimumLength: 32

    // Button with a fact: .tile, with the measures of design/Ajustes.dc.html.
    readonly property int tileRadius: 14
    readonly property int tilePadding: 14
    readonly property int tileGap: 9

    // Side item, content sheet and settings rows: .nav, .sheet, .set and .row.
    readonly property int sideItemHeight: 34
    readonly property int sideItemPadding: 10
    readonly property int sideItemRadius: 9
    readonly property int sideItemGap: 10
    readonly property int sheetMargin: 6
    readonly property int groupPadding: 15
    readonly property int groupVerticalPadding: 3
    readonly property int rowHeight: 54
    readonly property int rowPadding: 9
    readonly property int rowGap: 13
    // The width a row keeps for its texts, in design/Ajustes.dc.html.
    readonly property int rowTextWidth: 130
    readonly property int wideRowTextWidth: 170
    readonly property int rowPictureSize: 32
    // A slider in a row, with its value.
    readonly property int rangeWidth: 246
    // Of min-width: larger letters get their room.
    readonly property real rangeValueWidth: 44 * Math.max(1, textFactor)
    readonly property int rangeGap: 12
    // The row that a search leads to: @keyframes mark.
    readonly property int markRoom: 8
    readonly property int markDuration: 1800
    readonly property real markHold: .55
    readonly property int groupTitlePadding: 8
    readonly property int groupTitleInset: 4

    // Windows of the applications. What the frame of src/decoration adds to them, which leaves them the line around the
    // sheet, and the sizes of design/Main.dc.html with that frame.
    readonly property int frameSide: 5
    readonly property int frameTop: 41
    readonly property int contentLine: 1
    readonly property int minimumWindowWidth: 420
    readonly property int minimumWindowHeight: 400

    // Dialogs: .veil and .dlg.
    readonly property color dialogVeil: Qt.rgba(5/255, 28/255, 34/255, .36)
    readonly property int dialogWidth: 410
    readonly property int dialogRadius: 20
    readonly property int dialogPadding: 20
    readonly property int dialogSpacing: 14
    readonly property int dialogMargin: 16
    readonly property int dialogTextGap: 3
    // The lines of what helps to decide: dlg.rows of design/Main.dc.html.
    readonly property int dialogFactGap: 4
    readonly property int dialogFactSpacing: 12
    readonly property int dialogFactWidth: 92
    readonly property int dialogButtonGap: 8
    readonly property int dialogCodeSize: 38
    readonly property int dialogCodePadding: 12
    readonly property int dialogCodeRadius: 14

    // Bar: .strip, .isl and .pg.
    readonly property int barMargin: 8
    readonly property int barOffset: 7
    readonly property int fullBarPadding: 4
    readonly property int islandPadding: 3
    readonly property int islandSpacing: 1
    readonly property int islandButtonHeight: 30
    readonly property int islandButtonPadding: 10
    readonly property int islandButtonGap: 7
    readonly property int pagerPadding: 5
    readonly property int pagerSpacing: 3
    readonly property int pageWidth: 23
    readonly property int currentPageWidth: 33
    readonly property int pageHeight: 22
    readonly property int pageRadius: 7
    // The button with the waves, from the markup of design/Main.dc.html.
    readonly property int systemButtonPadding: 9
    readonly property int systemIconSize: 21
    readonly property real systemIconStroke: 2.6

    // Dock: .dock, .dk, .dsep, .tide and .tip.
    readonly property int dockMargin: 10
    readonly property int dockSpacing: 4
    readonly property int dockPadding: 7
    readonly property int dockLongPadding: 9
    readonly property int edgeDockLongPadding: 10
    readonly property int dockItemRadius: 14
    readonly property real dockMagnification: .3
    readonly property real dockMagnificationReach: 2.3
    readonly property int dockHiddenOffset: 20
    readonly property int dockHotEdge: 7
    // How long a dock that hides waits after the pointer leaves, as much as its own slide. The prototype has no such time:
    // there it stays until the pointer has been over it, even if the pointer goes somewhere else.
    readonly property int dockLeaveDelay: 360
    // Before the state of the system in the dock, and before the time: .dst.
    readonly property int dockStateGap: 10
    readonly property int dockStateSpacing: 3
    readonly property int dockStateMargin: 8
    readonly property int dockClockWidth: 44
    readonly property int dockClockPadding: 8
    readonly property int dockClockSidePadding: 4
    // How far from the dock a window makes one that hides leave: dockAway() of design/Main.dc.html.
    readonly property int dockZoneMargin: 14
    readonly property real pressedIconScale: .92
    readonly property int hopHeight: 13
    readonly property int hopDuration: motionEnabled ? 550 : 0
    readonly property real hopPeak: .4
    readonly property real dockSeparatorLength: .62
    readonly property int dockSeparatorMargin: 5
    readonly property int tideOffset: 6
    readonly property int tideWidth: 6
    readonly property int activeTideWidth: 20
    readonly property int tideThickness: 3
    readonly property int tideRadius: 2
    readonly property real tideOpacity: .75
    readonly property int tideDuration: motionEnabled ? 300 : 0
    readonly property int tipGap: 14
    readonly property int tipRadius: 9
    readonly property int tipPadding: 11
    readonly property int tipVerticalPadding: 5
    readonly property int labelledItemWidth: 178
    readonly property int labelledItemMinimumWidth: 46
    readonly property real labelledIconScale: .74
    readonly property int labelledItemStart: 6
    readonly property int labelledItemEnd: 11
    readonly property int labelledItemGap: 8

    // Of windows: the markup of design/Main.dc.html, .panel, .lay and .asst.
    readonly property int previewRadius: 18
    readonly property int panelRadius: 20
    readonly property int panelPadding: 12
    readonly property real panelDensity: .1
    readonly property int panelGap: 10
    // .tn of design/orla-kit.css, and the row of design/Avisos.dc.html. The picture of a notice fills its icon, with
    // the application in a corner.
    readonly property int noticeWidth: 350
    readonly property int noticeRadius: 17
    readonly property int noticePadding: 12
    readonly property int noticeGap: 11
    readonly property real noticeDensity: .14
    readonly property int noticeIconSize: 38
    readonly property int noticeBadgeSize: 18
    readonly property int noticeBadgeOffset: 4
    readonly property real noticeTitleLeading: 1.3
    readonly property real noticeLeading: 1.4
    readonly property int noticeCloseSize: 26
    readonly property int noticeSpacing: 9
    readonly property int noticeMargin: 12
    readonly property int noticeEdgeMargin: 14
    readonly property int noticeRoomWidth: 1340 // From here on they fit beside a dock in the middle.
    readonly property int noticeDuration: 340
    readonly property int noticeRise: 16
    readonly property int noticeButtonGap: 6
    readonly property int noticeRowRadius: 13
    readonly property int noticeRowPadding: 10
    readonly property int noticeRowGap: 4
    readonly property int noticeRowSpacing: 5
    readonly property int noticeRowIconSize: 34
    readonly property int noticeTimeGap: 8
    readonly property int noticeHeaderStart: 8
    readonly property int noticeHeaderEnd: 4
    readonly property int noticeHeaderTop: 2
    readonly property int noticeHeaderBottom: 10
    readonly property int noticeHeaderGap: 4
    readonly property int noticeCaptionTop: 6
    readonly property int noticeCaptionBottom: 5
    // And around the list, in the window of the application. The space at the sides is with the frame.
    readonly property int noticeWindowPadding: 12
    readonly property int noticeSheetPadding: 8
    readonly property int noticeSheetRadius: 12
    readonly property int noticeEmptyHeight: 220
    readonly property int noticeFilterHeight: 32
    readonly property int noticeFilterPadding: 12
    readonly property int noticeFilterGap: 6
    readonly property int noticeFilterInset: 4
    readonly property int noticeFilterBottom: 10
    readonly property int noticeFilterLine: 2
    readonly property int noticeFootTop: 10
    readonly property int noticeFootGap: 8
    readonly property int noticeFootInset: 4
    // What is shared (spec 0023): open for as long as a notice is on the screen, and then only its mark.
    readonly property int sharingOpenTime: 6500
    readonly property int sharingCloseTime: 360
    // The badge of the bell and of the time: .bdg.
    readonly property int badgeSize: 17
    readonly property int badgeRadius: 9
    readonly property int badgeTextSize: 11
    readonly property int badgePadding: 5
    readonly property int dockBadgeOffset: 12
    readonly property int dockBadgeTop: 9
    // The calendar beside the notices, of design/Main.dc.html.
    readonly property int calendarWidth: 680
    readonly property int calendarGap: 12
    readonly property int calendarMonthWidth: 280
    readonly property int calendarNoticesWidth: 300
    readonly property int calendarHeight: 380
    readonly property int calendarPadding: 6
    readonly property int calendarVerticalPadding: 4
    readonly property int calendarSpacing: 6
    readonly property int calendarDayHeight: 36
    readonly property int calendarDayRadius: 10
    readonly property int calendarDayGap: 2
    readonly property int calendarMarkSize: 4
    readonly property int calendarMarkOffset: 4
    readonly property int calendarItemsTop: 10
    readonly property int calendarItemsGap: 7
    readonly property int calendarItemGap: 9
    readonly property int calendarOpenTop: 3
    readonly property int dotSize: 8
    // "A seguir", on the desktop.
    readonly property int widgetSpacing: 12
    readonly property int agendaGap: 9
    readonly property int agendaMarkTop: 5
    // The prototype has no widget of the performance. Half of the gap of .wgt between the name and its bar, and the thickness
    // of the bar with the sound that goes out, in the panel of the sound of design/Main.dc.html.
    readonly property int performanceBarGap: 5
    readonly property int performanceBarHeight: 4
    readonly property int layoutsWidth: 300
    readonly property int layoutsGap: 8
    // How long the panel stays after the pointer left it: hubOut of design/Main.dc.html.
    readonly property int layoutsLeaveDelay: 260
    readonly property int layoutGap: 8
    readonly property real layoutRatio: 16 / 10
    readonly property int layoutRadius: 9
    readonly property int layoutZoneRadius: 5
    readonly property real layoutZoneMargin: 1.5
    readonly property int layoutsLineTop: 11
    readonly property int layoutsLineInset: 2
    readonly property int layoutsLineBottom: 7
    readonly property int layoutsDesktopsTop: 7
    readonly property int layoutsDesktopsEnd: 4
    readonly property int layoutsPageSize: 28
    readonly property int layoutsPageGap: 6
    readonly property real switcherTop: .46
    readonly property int switcherRadius: 24
    readonly property int switcherPadding: 14
    readonly property int switcherGap: 6
    readonly property int switcherMargin: 12
    readonly property int switcherItemWidth: 112
    readonly property int switcherItemRadius: 15
    readonly property int switcherItemPadding: 8
    readonly property int switcherItemVerticalPadding: 12
    readonly property int switcherItemGap: 8
    readonly property int switcherIconSize: 60
    readonly property int switcherMarkWidth: 2
    readonly property int offerPadding: 20
    readonly property int offerSpacing: 16
    readonly property int offerItemWidth: 128
    readonly property int offerItemGap: 8

    // Quick panel: .tile, .duo, .chev, .rd, .qls, .qrow and .qpg, with the markup of design/Main.dc.html.
    readonly property int quickWidth: 376
    readonly property int quickSpacing: 9
    readonly property int quickTileSpacing: 8
    readonly property int quickTileRadius: 14
    readonly property int quickTilePadding: 12
    readonly property int quickTileVerticalPadding: 11
    readonly property int quickTileEndPadding: 2
    readonly property int quickTileGap: 11
    readonly property int roundSize: 34
    readonly property int chevronSize: 30
    readonly property int chevronMargin: 7
    // The symbols before and after the sliders.
    readonly property int quickLevelStart: 26
    readonly property int quickLevelEnd: 34
    readonly property int quickLevelGap: 8
    readonly property int quickFooterTop: 2
    readonly property int quickFooterEnd: 4
    readonly property int quickFooterStart: 10
    readonly property int quickFooterSpacing: 2
    readonly property int quickHeaderGap: 6
    readonly property int quickCaptionTop: 4
    readonly property int quickCaptionPadding: 8
    readonly property int quickCaptionBottom: 6
    readonly property int quickNotePadding: 10
    readonly property int quickListPadding: 4
    readonly property int quickRowHeight: 50
    readonly property int quickRowRadius: 11
    readonly property int quickRowPadding: 8
    readonly property int quickRowVerticalPadding: 6
    readonly property int quickRowGap: 8
    readonly property int quickRowSliderWidth: 128
    readonly property int quickFootHeight: 40
    readonly property int quickSwitchMargin: 6
    // The button in a row.
    readonly property int smallButtonHeight: 30
    readonly property int smallButtonPadding: 11
    readonly property int quickPageShift: 18
    // From a vertical dock without a bar: popPos() of design/Main.dc.html.
    readonly property int floatingDockPanelGap: 20
    readonly property int edgeDockPanelGap: 9
    // Of the state of the computer: the button of the bar, .stq in the dock and in a vertical one.
    readonly property int barStatesGap: 11
    // The battery of the bar in design/Main.dc.html, a picture of 30 by 16 units.
    readonly property int batteryWidth: 27
    readonly property int batteryHeight: 15
    readonly property real batteryLevelWidth: 19.4
    readonly property real batteryLeastLevelWidth: 1.5
    readonly property color charging: accentColor("mata")
    readonly property int dockStatesGap: 9
    readonly property int dockStatesColumnGap: 7

    // What a key just changed: .osd, with showOsd() of design/orla-aparelhos.js.
    readonly property int meterWidth: 270
    readonly property int meterRadius: 18
    readonly property int meterPadding: 12
    readonly property int meterEndPadding: 16
    readonly property int meterBottomPadding: 14
    readonly property int meterCircle: 40
    readonly property int meterTextGap: 10
    readonly property int meterBarGap: 7
    readonly property int meterDuration: 1500

    // White text over a picture: the text-shadow of .dico .lb, as one soft rectangle that is just dark enough.
    readonly property int textShadeRoom: 14
    readonly property var textShade: [{ y: 0, blur: 18, color: Qt.rgba(4/255, 26/255, 32/255, .3) }]
    // Over a light fill it has to be darker.
    readonly property var textShadeOverFill: [{ y: 0, blur: 18, color: Qt.rgba(4/255, 26/255, 32/255, .4) }]

    // The files of the desktop: .dico of design/orla-kit.css, with grid() of design/Main.dc.html. In Theme.shadow2 terms,
    // the blur of a filter: drop-shadow() is twice its number.
    readonly property var desktopIconSizes: ({ s: { cell: 88, icon: 42 }, m: { cell: 100, icon: 52 }, l: { cell: 118, icon: 66 } })
    readonly property int desktopIconsLeft: 12
    readonly property int desktopIconsTop: 13
    readonly property int desktopIconsWidthRoom: 24 // Of the screen, that no cell takes.
    readonly property int desktopIconsHeightRoom: 20
    readonly property int desktopIconGap: 4 // Between two of them, inside of a cell.
    readonly property int desktopIconExtraHeight: 6 // Of a cell, more than its width.
    readonly property int desktopIconRadius: 12
    readonly property int desktopIconPadding: 4
    readonly property int desktopIconTop: 8
    readonly property int desktopIconBottom: 6
    readonly property int desktopIconSpacing: 3
    readonly property int desktopNamePadding: 6
    readonly property int desktopNameVerticalPadding: 1
    readonly property int desktopNameRadius: 6
    readonly property int desktopNameFieldHeight: 26
    readonly property real desktopNameLeading: 1.25
    readonly property real desktopCutOpacity: .45
    readonly property color desktopIconFill: Qt.rgba(1, 1, 1, highContrast ? .3 : .14)
    readonly property color desktopIconSelection: Qt.rgba(1, 1, 1, .22)
    readonly property color desktopIconLine: Qt.rgba(1, 1, 1, highContrast ? 1 : .35)
    // The shadow alone is not enough for everybody.
    readonly property color desktopNameFill: highContrast ? Qt.rgba(4/255, 26/255, 32/255, .85) : "transparent"
    readonly property var desktopIconShade: [{ y: 2, blur: 10, color: Qt.rgba(5/255, 30/255, 38/255, .28) }]
    readonly property var desktopNameShade: [{ y: 0, blur: 3, color: Qt.rgba(4/255, 26/255, 32/255, .75) }, { y: 1, blur: 6, color: Qt.rgba(4/255, 26/255, 32/255, .7) }]

    // Overview: .ovs, .ovd, .ovt, .ovm, .ovn, .ova, .ovx and .ovl, with ovGeo() of design/Main.dc.html.
    readonly property color overviewVeil: highContrast ? Qt.rgba(6/255, 30/255, 37/255, .8) : Qt.rgba(6/255, 30/255, 37/255, .44)
    readonly property int overviewBlur: 16
    // What is over the wallpaper is white in both themes, and so is the focus there, as in the lock screen: .lk.
    readonly property color overviewInk: "#ffffff"
    readonly property int overviewStripTop: 14
    readonly property int overviewStripTopPadding: 6
    readonly property int overviewStripSidePadding: 20
    readonly property int overviewStripBottomPadding: 4
    readonly property int overviewStripGap: 16
    readonly property int overviewStripRise: 7
    readonly property int overviewDesktopRadius: 13
    readonly property color overviewDesktopLine: Qt.rgba(1, 1, 1, .35)
    readonly property int overviewCurrentLine: 3
    readonly property int overviewDesktopLift: 2
    readonly property real overviewDropScale: 1.05
    readonly property int overviewDropLine: 3
    readonly property color overviewDropOuterLine: Qt.rgba(1, 1, 1, .7)
    readonly property var overviewDesktopShadow: [{ y: 8, blur: 22, color: Qt.rgba(3/255, 20/255, 26/255, .34) }]
    readonly property var overviewCurrentShadow: [{ y: 10, blur: 28, color: Qt.rgba(3/255, 20/255, 26/255, .4) }]
    readonly property int overviewMarkRadius: 4
    readonly property color overviewMark: Qt.alpha(frameBase, .95)
    readonly property color overviewMarkLine: Qt.rgba(0, 20/255, 26/255, .2)
    readonly property var overviewMarkShadow: [{ y: 2, blur: 6, color: Qt.rgba(0, 20/255, 26/255, .3) }]
    readonly property int overviewNameHeight: 28
    readonly property int overviewNameGap: 7
    readonly property int overviewNamePadding: 10
    readonly property int overviewNameRadius: 8
    readonly property int overviewNameSpacing: 6
    readonly property int overviewNameMaximumWidth: 180
    readonly property color overviewNameFill: Qt.rgba(1, 1, 1, .16)
    readonly property real overviewPencilOpacity: .9
    readonly property int overviewAddMaximumWidth: 128
    readonly property int overviewAddSpacing: 4
    readonly property color overviewAddFill: Qt.rgba(1, 1, 1, .12)
    readonly property color overviewAddLitFill: Qt.rgba(1, 1, 1, .22)
    readonly property real overviewAddLine: 1.5
    readonly property int overviewWindowRadius: 12
    readonly property int overviewTitleGap: 8
    readonly property int overviewTitleSpacing: 7
    readonly property int overviewToolsBottom: 50
    readonly property real overviewEmptyPlace: .42
    readonly property int overviewEmptySize: 18
    readonly property int overviewDragThreshold: 6
    readonly property int roundButtonSize: 28
    readonly property int roundButtonOffset: 9
    readonly property real roundButtonHiddenScale: .8
    // Next to the pointer while something is dragged: "dragStyle" of design/Main.dc.html.
    readonly property point draggedOffset: Qt.point(12, 10)
    readonly property int draggedRadius: 12
    readonly property int draggedPadding: 8
    readonly property int draggedEndPadding: 13
    readonly property int draggedVerticalPadding: 6
    readonly property int draggedSpacing: 8
    readonly property int draggedIconSize: 24
    readonly property int draggedNameWidth: 170

    // Menus and panels: .menu, .panel and .flash.
    readonly property int menuMinimumWidth: 228
    readonly property int menuMaximumWidth: 320
    readonly property int menuPadding: 6
    readonly property int menuRadius: 14
    readonly property int menuItemHeight: 32
    readonly property int menuItemPadding: 9
    readonly property int menuItemRadius: 8
    readonly property int menuItemGap: 10
    readonly property int menuLineMargin: 5
    readonly property int menuLineInset: 8
    readonly property real menuDisabledOpacity: .4
    // The prototype has no menu inside of another one. It waits as the panel of the layouts does, so that the pointer may
    // cross other lines on its way.
    readonly property int menuBranchDelay: layoutsLeaveDelay
    readonly property real popScale: .98
    readonly property int menuGap: 9
    readonly property int screenMargin: 8
    readonly property real menuDensity: .16
    readonly property int messageRadius: 12
    readonly property int messagePadding: 16
    readonly property int messageVerticalPadding: 9
    // The prototype has it 112 from the bottom, which is this from the dock of its default style.
    readonly property int messageGap: 26
    readonly property int overviewMessageGap: 74

    // Menu of applications: .lp, .lbox and .lapp.
    readonly property color veil: Qt.rgba(6/255,34/255,42/255,.34)
    readonly property int launcherWidth: 760
    readonly property int launcherHeight: 640
    readonly property int launcherRadius: 26
    readonly property int launcherPadding: 20
    readonly property int launcherSpacing: 14
    readonly property real launcherDensity: .12
    readonly property int launcherFieldHeight: 46
    readonly property int launcherFieldRadius: 14
    readonly property int launcherFieldPadding: 42
    readonly property int launcherFieldIconOffset: 14
    readonly property int launcherCellWidth: 90
    readonly property int launcherItemRadius: 16
    readonly property int launcherIconSize: 58
    readonly property int launcherMargin: 12
    readonly property int launcherTopMargin: 52
    readonly property int launcherCellGap: 4
    readonly property int launcherCaptionPadding: 8
    readonly property int launcherCaptionGap: 4
    readonly property int launcherFilesCaptionPadding: 12
    readonly property int launcherFileHeight: 42
    readonly property int launcherFileIconSize: 26
    readonly property int launcherFiles: 7
    readonly property int launcherItemTopPadding: 13
    readonly property int launcherItemPadding: 4
    readonly property int launcherItemBottomPadding: 10
    readonly property int launcherIconGap: 8
    readonly property int launcherIconLift: 3
    readonly property real launcherPressedIconScale: .94
    readonly property int launcherFooterPadding: 12
    readonly property int launcherFooterSpacing: 4
    readonly property int emptyPadding: 32
    readonly property int emptySpacing: 6

    // Widgets and cards: .wgt, .pick and .mini.
    readonly property int widgetWidth: 236
    readonly property int widgetRadius: 20
    readonly property int widgetPadding: 17
    readonly property int widgetVerticalPadding: 15
    readonly property int widgetMargin: 18
    readonly property int widgetTopMargin: 19
    readonly property int widgetClockSize: 58
    readonly property int widgetClockGap: 9
    // The one of the media has its own padding in design/Main.dc.html.
    readonly property int mediaWidgetPadding: 12
    readonly property int mediaWidgetVerticalPadding: 11
    readonly property int mediaWidgetGap: 10
    readonly property int cardRadius: 16
    readonly property int cardPadding: 6
    readonly property int cardBottomPadding: 9
    readonly property int cardTextPadding: 8
    readonly property int cardTextGap: 10
    readonly property int cardNoteGap: 1
    readonly property int cardLift: 2
    readonly property real chosenCardLine: 2.5
    readonly property int cardSpacing: 14
    readonly property int styleCardMinimumWidth: 196
    readonly property int pictureRadius: 11
    // Of the windows in the small picture of a style: O.mini() of design/orla-janelas.js.
    readonly property real pictureFrameOpacity: .94
    readonly property color pictureIcon: Qt.rgba(1, 1, 1, .85)
    readonly property var pictureShadow: [{ y: 3, blur: 10, color: Qt.rgba(0, 20/255, 26/255, .25) }]
    // A page of the settings: design/Ajustes.dc.html.
    readonly property real pageLeading: 1.45
    readonly property int pageMaximumWidth: 700
    readonly property int pageSidePadding: 30
    readonly property int pageTopPadding: 26
    readonly property int pageBottomPadding: 34
    readonly property int pageTitleSpacing: 5
    readonly property int pageSpacing: 14
    readonly property int pageHeadingGap: 2
    // The way back from the page of one network or device.
    readonly property int backButtonTop: -6
    readonly property int backButtonLeft: -4
    readonly property int backButtonPadding: 9
    readonly property int sideWidth: 246 // Of design/Ajustes.dc.html.
    readonly property int filesSideWidth: 204 // Of the others: --sw.
    readonly property int narrowSideWidth: 54
    readonly property int sidePadding: 10
    readonly property int narrowSidePadding: 8
    readonly property int sideTopPadding: 4
    readonly property int sideSpacing: 2
    readonly property int sideListBottom: 10
    readonly property int sideBottomPadding: 12
    readonly property int sideSearchTop: 6
    readonly property int sideSearchBottom: 4
    readonly property int sideCaptionPadding: 10
    readonly property int sideCaptionTop: 12
    readonly property int sideCaptionBottom: 5
    readonly property int accountHeight: 56
    readonly property int accountGap: 11
    readonly property int faceSize: 38
    readonly property int faceLetterSize: 16
    // On .face, over every color of an account: #fff in design/orla-kit.css.
    readonly property color faceInk: "#ffffff"
    // The top of "Contas" in design/Ajustes.dc.html.
    readonly property int largeFaceSize: 92
    readonly property int largeFaceLetter: 40
    readonly property int accountHeadRadius: 20
    readonly property int accountHeadPadding: 20
    readonly property int accountHeadGap: 22
    readonly property int accountHeadTextWidth: 260
    readonly property real accountNameSize: 23 * textFactor
    readonly property int smallFaceSize: 35
    readonly property int smallFaceLetter: 15
    readonly property int smallFaceGap: 7
    readonly property int smallFaceTop: 14
    readonly property int rowFaceSize: 36
    // At the bottom of the menu of applications: design/Main.dc.html.
    readonly property int launcherFaceSize: 34
    readonly property int launcherAccountGap: 10
    readonly property int launcherAccountRadius: 10
    readonly property int summaryRadius: 20
    readonly property int summaryPadding: 16
    readonly property int summaryGap: 20
    readonly property int summaryPictureWidth: 300
    readonly property int summaryPictureMinimumWidth: 250
    readonly property int summaryTextWidth: 230
    readonly property int summaryNameSize: 23
    readonly property int summaryNoteGap: 3
    readonly property int summaryButtonsTop: 16
    readonly property int summaryButtonsGap: 8
    readonly property int tileMinimumWidth: 150
    readonly property int tileSpacing: 10
    readonly property int removeButtonSize: 28
    readonly property int removeButtonMargin: 8
    readonly property int removeButtonBottom: 9
    readonly property int themeCardMinimumWidth: 118
    readonly property int themeCardSpacing: 12
    readonly property int wallpaperCardMinimumWidth: 124
    readonly property int wallpaperCardSpacing: 11
    readonly property int wallpaperCardRadius: 10
    readonly property int wallpaperCardTextGap: 7
    readonly property int wallpaperPreviewRadius: 16
    readonly property int centeredCardTextGap: 9
    readonly property int lockCardMinimumWidth: 138
    readonly property int lockCardSpacing: 12
    readonly property int previewWidth: 330
    readonly property int previewTopGap: 2
    readonly property int previewBottomGap: 8
    readonly property int bannerHeight: 190
    readonly property int bannerRadius: 18
    readonly property int bannerPadding: 24
    readonly property int bannerBottomPadding: 22
    readonly property int bannerNameSize: 32
    readonly property int bannerNameGap: 10
    readonly property color bannerShade: Qt.rgba(6/255, 36/255, 44/255, .55)
    // The windows in the cards of the themes, always with the colors of both themes.
    readonly property var pictureThemes: ({
        light: { frame: "#e6eeee", sheet: "#fcfdfd" },
        dark: { frame: "#1d2c32", sheet: "#111b20" }
    })
    readonly property var pictureWindowShadow: [{ y: 6, blur: 18, color: Qt.rgba(0, 20/255, 26/255, .3) }]
    readonly property int pageTitleGap: 16
    // The sound: its card at the top, what comes out of the output, the device in use and .eqs.
    readonly property int soundHeadPadding: 18
    readonly property int soundHeadTop: 14
    readonly property int soundHeadBottom: 14
    readonly property int soundHeadGap: 14
    // The slider is two pixels higher than there, and stands in a line of text that goes on below it.
    readonly property int soundHeadTextGap: 5
    readonly property int soundHeadLineRest: 4
    readonly property int soundMeterInset: 50
    readonly property int soundMeterTop: 13
    readonly property int soundMeterHeight: 4
    readonly property int usedMarkGap: 6
    // The files: .bar, .foot, .fg, .fi, .fr, .marq and [data-over] of design/orla-kit.css, and design/Arquivos.dc.html.
    readonly property int toolBarHeight: 50
    readonly property int toolBarPadding: 10
    readonly property int toolBarGap: 6
    readonly property int footHeight: 32
    readonly property int footPadding: 14
    readonly property int footGap: 12
    readonly property int addressWidth: 170
    readonly property int addressLeastWidth: 96
    readonly property int addressPadding: 5
    readonly property int addressTextPadding: 7
    readonly property int crumbHeight: 28
    readonly property int crumbRadius: 7
    readonly property int crumbPadding: 8
    readonly property int crumbLeast: 5 // Of its text. Our own: the prototype leaves the separator alone.
    readonly property int findWidth: 176
    readonly property int sortMenuOffset: 120
    readonly property int findLeastWidth: 88
    readonly property int smallSegmentWidth: 32
    readonly property int smallSegmentHeight: 28
    readonly property int filesPadding: 14
    readonly property int fileTileWidth: 108
    readonly property int fileTileGap: 4
    readonly property int fileTileRadius: 12
    readonly property int fileTileTop: 10
    readonly property int fileTilePadding: 6
    readonly property int fileTileBottom: 8
    readonly property int fileTileSpacing: 7
    readonly property int filePictureWidth: 76
    readonly property int filePlaceHeight: 58
    readonly property int filePictureHeight: 50
    readonly property int filePictureRadius: 7
    readonly property int fileIconSize: 54
    readonly property real fileNameLeading: 1.3
    readonly property int fileRowHeight: 38
    readonly property int fileRowRadius: 9
    readonly property int fileRowPadding: 12
    readonly property int fileRowGap: 12
    readonly property int fileRowIconSize: 24
    readonly property int fileRowPictureWidth: 34
    readonly property int fileRowIconGap: 11
    readonly property int fileKindWidth: 130
    readonly property int fileDateWidth: 150
    readonly property int fileSizeWidth: 84
    readonly property int fileHeadHeight: 28
    readonly property int fileNarrowKindWidth: 150
    readonly property int fileNarrowWidth: 600 // Of the list: below it, only the first two columns.
    readonly property int fileNarrowestWidth: 380 // And only the name.
    readonly property int fileNameFieldHeight: 28
    readonly property int fileNameFieldPadding: 6
    readonly property real cutOpacity: .5
    // The mark of a link, which only exists here.
    readonly property int linkMarkOut: 2
    readonly property real linkMarkPart: .36
    readonly property color marquee: Qt.alpha(accent, .18)
    readonly property int marqueeRadius: 5
    readonly property int marqueeThreshold: 5
    readonly property int marqueeEdge: 20
    readonly property int marqueeStep: 12
    readonly property int fileDragThreshold: 6
    readonly property int dropRadius: 10
    readonly property int dropLine: 2
    readonly property int placeCardWidth: 168
    readonly property int placeCardGap: 10
    readonly property int placeCardPadding: 13
    readonly property int placeCardSpacing: 11
    readonly property int filesCaptionTop: 20
    readonly property int filesCaptionBottom: 8
    readonly property int filesCaptionInset: 4
    readonly property int trashBarStart: 16
    readonly property int trashBarEnd: 10
    readonly property int trashBarVerticalPadding: 9
    readonly property int trashBarGap: 12
    readonly property int emptyHeight: 240
    readonly property int emptyGap: 6
    readonly property int emptyWidth: 420
    readonly property int infoWidth: 218
    readonly property int infoPadding: 16
    readonly property int infoVerticalPadding: 20
    readonly property int infoGap: 12
    readonly property int infoPictureHeight: 118
    readonly property int infoIconSize: 84
    readonly property int infoFactGap: 9
    readonly property int infoFactsTop: 13
    readonly property real infoNameLeading: 1.35
    readonly property int usedPadding: 10
    readonly property int usedGap: 6
    readonly property int usedBottom: 22 // With the padding of the side.
    readonly property int usedBarHeight: 5
    readonly property int usedBarRadius: 3
    readonly property int dialogPictureSize: 46
    readonly property int dialogPictureGap: 14
    // What the prototype never needs: how an operation goes on, and the applications for a file.
    readonly property int progressWidth: 120
    readonly property int smallToolSize: 24
    readonly property int applicationRowHeight: 38
    readonly property int applicationListHeight: 268
    // What is dragged: dragStyle of design/Main.dc.html.
    readonly property int dragOffset: 12
    readonly property int dragTopOffset: 10
    readonly property int dragRadius: 12
    readonly property int dragStart: 8
    readonly property int dragEnd: 13
    readonly property int dragVerticalPadding: 6
    readonly property int dragGap: 8
    readonly property int dragIconSize: 24
    readonly property int dragNameWidth: 170

    // The notes: design/Notas.dc.html.
    readonly property int notesSideWidth: 218
    readonly property int notesFindGap: 6
    readonly property int notesFindBottom: 8
    readonly property int noteItemHeight: 48
    readonly property int noteItemGap: 10
    readonly property int noteItemIconSize: 24
    readonly property real noteItemLeading: 1.3
    readonly property int noteNamePadding: 8
    readonly property int noteNameLeast: 60
    readonly property int noteStatePadding: 6
    readonly property int noteSmallLetter: 13
    readonly property int noteLargeLetter: 19
    readonly property int noteStripPadding: 8
    readonly property int noteFieldLeast: 40
    readonly property int noteHitsPadding: 4
    readonly property int noteTextPadding: 24
    readonly property int noteTextWidth: 660
    readonly property real noteTextLeading: 1.65
    readonly property int emptyButtonTop: 12

    // The calculator: design/Calculadora.dc.html.
    readonly property int calcPadding: 12
    readonly property int calcGap: 10
    readonly property int calcShownBasis: 96
    readonly property int calcShownLeast: 84
    readonly property int calcShownSidePadding: 8
    readonly property int calcShownPadding: 6
    readonly property int calcWrittenLeast: 24
    readonly property real calcResultLeading: 1.15
    readonly property real calcResultSpacing: -.03
    readonly property int calcKeysBasis: 340
    readonly property int calcKeyGap: 7
    readonly property int calcKeyRadius: 14
    readonly property int calcFunctionHeight: 34
    readonly property int calcFunctionGap: 6
    readonly property int calcHistoryRadius: 12
    readonly property int calcHistoryPadding: 6
    readonly property int calcHistoryItemHeight: 50
    readonly property int calcEmptyHeight: 200

    // The clock: design/Relogio.dc.html.
    readonly property int clockPadding: 6
    readonly property int clockTabsGap: 10
    readonly property int clockDialSize: 178
    readonly property int clockHeadGap: 30
    readonly property int clockHeadTop: 26
    readonly property int clockHeadSide: 20
    readonly property int clockHeadBottom: 22
    readonly property real clockTimeSize: 46 * textFactor
    readonly property real clockTimeSpacing: -.035
    readonly property real clockTimeLeading: 1.05
    readonly property int clockDateTop: 6
    readonly property int clockCitiesTop: 8
    readonly property int clockCitiesSide: 12
    readonly property int clockCityHeight: 48
    readonly property int clockCityPadding: 12
    readonly property int clockCityGap: 12
    readonly property real clockCityLeading: 1.3
    readonly property int clockCityButtonSize: 28
    readonly property int watchTop: 34
    readonly property int watchBottom: 16
    readonly property int watchGap: 22
    readonly property real watchTimeSize: 74 * textFactor
    readonly property real watchTimeSpacing: -.04
    readonly property int watchButtonLeast: 104
    readonly property int watchButtonGap: 10
    readonly property int watchLapsWidth: 400
    readonly property int watchLapPadding: 12
    readonly property int watchLapVerticalPadding: 9
    readonly property int watchLapColumn: 110
    readonly property int timerPadding: 20
    readonly property int timerRingSize: 232
    readonly property int timerRingRadius: 107
    readonly property int timerRingWidth: 9
    readonly property real timerTimeSize: 50 * textFactor
    readonly property int timerStateTop: 8
    readonly property int timerPresetGap: 7
    // How often what moves on its own is drawn again. The end of the fastest hand goes less than a pixel each time.
    readonly property int clockHandStep: 125
    readonly property int clockDigitStep: 33

    // The gallery: design/Galeria.dc.html, and .shot of design/orla-kit.css.
    readonly property int shotGap: 12
    readonly property int shotPadding: 14
    readonly property int shotRadius: 13
    readonly property real shotShape: 5 / 8 // The height, for a width of 1.
    readonly property real shotHoverScale: 1.04
    readonly property int shotDuration: motionEnabled ? 400 : 0
    readonly property int shotNameMargin: 8
    readonly property int shotNamePadding: 9
    readonly property int shotNameVerticalPadding: 4
    readonly property int shotNameRadius: 8
    readonly property color shotNameGround: Qt.rgba(8 / 255, 30 / 255, 36 / 255, highContrast ? .9 : .66)
    readonly property int shotStarSize: 26
    readonly property color starColor: "#f4c453"
    readonly property int galleryTitlePadding: 8
    readonly property int gallerySliderWidth: 120
    readonly property int galleryEmptyTop: 60
    // One picture is always on a dark ground, which has its own colors.
    readonly property color stageGround: "#0b1519"
    readonly property color stageInk: "#eef6f6"
    readonly property color stageInk2: highContrast ? stageInk : "#c3d2d4"
    readonly property color stageInk3: highContrast ? "#c8d6d8" : "#94a8ab"
    readonly property color stageLine: Qt.rgba(205 / 255, 238 / 255, 240 / 255, highContrast ? .5 : .13)
    readonly property color stageFill2: Qt.rgba(205 / 255, 238 / 255, 240 / 255, highContrast ? .3 : .17)
    readonly property color stageAccent: accentOnDark
    readonly property int stageZoomWidth: 48
    readonly property int stageNameGap: 10
    readonly property int stageArrowSize: 42
    readonly property int stageArrowMargin: 12
    readonly property color stageArrowGround: Qt.rgba(8 / 255, 24 / 255, 29 / 255, highContrast ? .9 : .66)
    readonly property int stageDuration: motionEnabled ? 220 : 0
    readonly property int stageMostZoom: 8
    readonly property real stageZoomStep: 1.4
    readonly property real stageWheelStep: 1.16
    readonly property real stageDoubleClickZoom: 2.6
    readonly property int stageSwipe: 60 // Not of the prototype, which has no gestures.
    readonly property int stageKeyStep: 80 // Also.
    readonly property int slideshowStep: 3500
    readonly property int stripWidth: 72
    readonly property int stripHeight: 46
    readonly property int stripRadius: 8
    readonly property int stripGap: 7
    readonly property int stripPadding: 12
    readonly property int stripVerticalPadding: 9
    readonly property int stripRing: 2
    readonly property real stripOpacity: .55

    // The media: design/Midia.dc.html.
    readonly property int mediaSideWidth: 214
    readonly property int trackHeight: 40
    readonly property color mediaGround: "#07151b"
    readonly property color mediaInk: "#ffffff"
    readonly property real mediaByOpacity: highContrast ? 1 : .85
    readonly property int mediaPadding: 28
    readonly property int mediaTitleTop: 26
    readonly property real mediaTitleSize: 34 * textFactor
    readonly property real mediaTitleLeading: 1.2
    readonly property real mediaTitleSpacing: -.025
    readonly property int mediaByTop: 4
    readonly property int mediaWaitBottom: 22
    readonly property int mediaStartSize: 76
    readonly property int mediaStartSymbol: 32
    readonly property color mediaStartInk: "#0d2a31"
    readonly property var mediaStartShadow: [{ y: 10, blur: 34, color: Qt.rgba(0, 0, 0, .34) }]
    readonly property int mediaBarPadding: 16
    readonly property int mediaBarTopPadding: 10
    readonly property int mediaBarBottomPadding: 14
    readonly property int mediaTimeWidth: 38
    readonly property int mediaTimeGap: 12
    readonly property int mediaButtonsTop: 4
    readonly property int mediaButtonsGap: 6
    readonly property int mediaPlaySize: 48
    readonly property int mediaPlaySymbol: 22
    readonly property int mediaPlayMargin: 4
    readonly property int mediaVolumeWidth: 140
    readonly property int mediaStep: 5000 // Milliseconds, of an arrow key.
    // Not of the prototype, which has no full screen: how long its bar stays after the pointer stops.
    readonly property int mediaBarStay: 2500
    // The ground of the waves, and then each one of them from the back to the front. One set for each of the four songs
    // of the prototype.
    readonly property list<var> waveColors: [
        ["#0c4452", "#5cc6cf", "#2b9aa8", "#146d7b", "#0a3a46"],
        ["#152f57", "#f0c05a", "#5b93dd", "#2a5fae", "#0f2447"],
        ["#3a2040", "#dba3d5", "#a565a0", "#6d3a69", "#2a1530"],
        ["#5e2519", "#ffd2a0", "#ee8a70", "#b84a35", "#451a11"]
    ]

    // The application of the calendar: design/Calendario.dc.html and .cday of design/orla-kit.css.
    readonly property int planPadding: 6
    readonly property int planGap: 6
    readonly property int planMonthWidth: 460
    readonly property int planMonthHeight: 400
    readonly property int planSideWidth: 244
    readonly property int planSideHeight: 330
    readonly property int planTitleOffset: 8
    readonly property int planHeadPadding: 10
    readonly property int planHeadVerticalPadding: 7
    readonly property int planDayPadding: 5
    readonly property int planDayBottom: 3
    readonly property int planNumberSize: 25
    readonly property int planItemGap: 2
    readonly property int planItemPadding: 6
    readonly property int planItemVerticalPadding: 2
    readonly property int planItemRadius: 6
    readonly property real planItemLeading: 1.3
    readonly property real planItemDensity: .13
    // Of the ink in the color of the text. The design has none, and leaves coral at 4.2:1.
    readonly property real planItemInk: .07
    readonly property int planMoreOffset: 4
    readonly property int planDropLine: 2
    readonly property int planDropRadius: 10
    readonly property int planDragStep: 5
    readonly property int planSideTop: 16
    readonly property int planSidePadding: 18
    readonly property int planSideBottom: 10
    readonly property real planDaySize: 44 * textFactor
    readonly property real planDaySpacing: -.04
    readonly property int planDayTextGap: 4
    readonly property int planListPadding: 10
    readonly property int planListTop: 4
    readonly property int planRowHeight: 46
    readonly property int planRowPadding: 10
    readonly property int planRowVerticalPadding: 7
    readonly property int planFreeOffset: 8
    readonly property int planFormPadding: 16
    readonly property int planFormGap: 13
    readonly property int planLabelGap: 5
    readonly property int planColorLabelGap: 6
    readonly property int planColorSize: 28
    readonly property int planColorSpacing: 8
    readonly property int planButtonSpacing: 8

    // The storage: its card at the top, from the section "store" of design/Ajustes.dc.html.
    readonly property int storagePadding: 18
    readonly property int storageWordGap: 8
    readonly property int storageBarTop: 14
    readonly property int storageBarHeight: 14
    readonly property int storageBarSpacing: 2
    readonly property int storageBarLeast: 5
    readonly property int storageNamesTop: 12
    readonly property int storageNameGap: 7
    readonly property int storageNameSpacing: 18
    readonly property int storageNameLineGap: 6
    readonly property color imageKind: accentColor("coral")
    readonly property color textKind: accentColor("sol")
    readonly property color musicKind: accentColor("ameixa")
    readonly property color videoKind: accentColor("ceu")
    readonly property int bandsTop: 14
    readonly property int bandsBottom: 10
    readonly property int bandsPadding: 8
    readonly property int bandsGap: 8
    readonly property int bandWidth: 26
    readonly property int bandHeight: 122
    readonly property int bandTrackWidth: 4
    readonly property int bandKnobSize: 20
    readonly property int bandKnobLine: 3
    // What a window of the shell adds around a surface for its shadow: the 14 and 40 of shadow2, without the last part
    // that nobody can see.
    readonly property int shadowRoom: 52
    // Behind the wallpaper, and in its place while there is none: .wall.
    readonly property color wallpaperBase: "#0f3038"
    // wallFx and wallDim of design/Main.dc.html.
    readonly property color wallpaperShade: "#04161b"
    // The lock screen, over the wallpaper in both themes: .lk of design/orla-kit.css and design/Bloqueio.dc.html.
    readonly property color lockInk: "#ffffff"
    readonly property color lockShade: "#041a21"
    readonly property color lockQuestionShade: "#051c23"
    readonly property color lockTextShade: "#03181e"
    readonly property color lockGlass: Qt.rgba(10/255, 40/255, 48/255, .38)
    readonly property color lockLitGlass: Qt.rgba(10/255, 40/255, 48/255, .56)
    readonly property color lockMenuGlass: Qt.rgba(8/255, 36/255, 44/255, .82)
    // In the place of the glass where there is no blur, and of the wallpaper with high contrast.
    readonly property color lockSolid: "#17343b"
    readonly property color lockContrast: "#0a1114"
    readonly property color lockShadow: Qt.rgba(2/255, 18/255, 24/255, .22)
    readonly property color lockFaceShadow: Qt.rgba(2/255, 18/255, 24/255, .35)
    readonly property color lockButton: "#ffffff"
    readonly property color lockLitButton: "#e3f2f3"
    readonly property color lockButtonInk: "#0d2a31"
    readonly property color lockWrong: "#ff9c86"
    readonly property color lockDial: Qt.rgba(10/255, 40/255, 48/255, .34)
    readonly property int lockButtonSize: 44
    readonly property int lockControlHeight: 48
    readonly property int lockCardRadius: 17
    readonly property int lockCardIcon: 36
    readonly property int lockCardsWidth: 390
    readonly property int lockCardsSpacing: 9
    readonly property int lockMenuWidth: 236
    readonly property int lockMenuRadius: 18
    readonly property int lockMenuRow: 42
    readonly property int lockMenuRowRadius: 12
    readonly property int lockStageDuration: 460
    // The small ones of design/Ajustes.dc.html.
    readonly property color lockPictureShade: Qt.rgba(4/255, 26/255, 33/255, .26)
    readonly property color lockPictureDial: Qt.rgba(10/255, 40/255, 48/255, .4)
    readonly property int wallpaperCenterWidth: 1200
    readonly property int wallpaperTileWidth: 420
    readonly property real wallpaperBlurScale: 1.06

    // The welcome (spec 0040), which the prototype does not have. Its texts and buttons over the sea are those of the lock
    // screen, its panel is that of the menu of applications, and its cards those of the settings. The sea has the color of
    // the person over the ground of the media. The rest is below.
    readonly property color welcomeSun: "#fff1d2" // The sand of the wallpaper "Orla", in full light.
    readonly property int welcomeWidth: 860
    readonly property int welcomePadding: 34
    readonly property int welcomeMargin: 24
    readonly property int welcomeTopRoom: 84 // The button that skips it, with the same margin above and a little below.
    readonly property int welcomeHeadGap: 22
    readonly property int welcomeFootGap: 24
    readonly property int welcomeDotGap: 7
    readonly property int welcomeMarkWidth: 132 // Twice that of "Sobre".
    readonly property int welcomeMarkGap: 26
    readonly property real welcomeTitleSize: 58 * textFactor // The clock of the desktop.
    readonly property int welcomeNoteGap: 14
    readonly property int welcomeNoteWidth: 560
    readonly property real welcomeWordsPlace: .335
    readonly property real welcomeButtonsPlace: .82
    readonly property int welcomeButtonPadding: 26
    readonly property int welcomeButtonGap: 12
    readonly property real welcomeSunPlace: .905
    readonly property int welcomeFaceSize: 116
    readonly property int welcomeFaceLetter: 50
    readonly property int welcomeSmallFaceSize: 46
    readonly property real welcomePictureWidth: .56
    readonly property int welcomePictureMost: 420
    readonly property int welcomePictureLeast: 120
    readonly property int welcomeMoveMinimumWidth: 176
    readonly property int welcomeBadgeSize: 24
    readonly property int welcomeBadgeMargin: 7
    readonly property int welcomePanelRise: 36
    readonly property int welcomePageShift: 56
    readonly property int welcomeRiseDistance: 22
    readonly property real welcomePopScale: .8
    readonly property int welcomeMarkOrders: 6 // Of the steps below, before the first word.
    readonly property int welcomeRiseStep: motionEnabled ? 110 : 0
    readonly property int welcomeRiseDuration: motionEnabled ? 760 : 0
    readonly property int welcomePopDuration: motionEnabled ? 420 : 0
    readonly property int welcomeMarkDuration: motionEnabled ? 1300 : 0
    readonly property int welcomeTideDuration: motionEnabled ? 1700 : 0
    readonly property int welcomeSkyDuration: motionEnabled ? 1100 : 0
    readonly property int welcomeSunDuration: motionEnabled ? 1500 : 0
    readonly property int welcomeMoveDuration: motionEnabled ? 4600 : 0

    // Motion.
    readonly property bool motionEnabled: motionRequested && !reducedMotion && !powerSaving
    readonly property int pressDuration: motionEnabled ? 120 : 0
    readonly property int swatchDuration: motionEnabled ? 150 : 0
    readonly property int quickDuration: motionEnabled ? 160 : 0
    readonly property int switchDuration: motionEnabled ? 260 : 0
    readonly property int mediumDuration: motionEnabled ? 280 : 0
    readonly property int dockSizeDuration: motionEnabled ? 130 : 0
    readonly property int dockSlideDuration: motionEnabled ? 360 : 0
    readonly property int dockDragThreshold: 9 // dockGrab of design/Main.dc.html.
    readonly property int popDuration: motionEnabled ? 200 : 0
    readonly property int previewDuration: motionEnabled ? 180 : 0
    readonly property int quickPageDuration: motionEnabled ? 240 : 0
    readonly property int offerDuration: motionEnabled ? 240 : 0
    readonly property int wallpaperDuration: motionEnabled ? 550 : 0
    readonly property int wideDuration: motionEnabled ? 420 : 0
    readonly property int fadeDuration: motionEnabled ? 250 : 0
    readonly property int liftDuration: motionEnabled ? 200 : 0
    readonly property int windowDuration: motionEnabled ? 340 : 0
    readonly property var easingCurve: [.22,.8,.24,1,1,1]
    // "ease", which a CSS transition uses when it names no curve.
    readonly property var standardCurve: [.25,.1,.25,1,1,1]

    // Shadows: y offset, blur and color in two layers.
    readonly property var shadow1: dark ? [{ y: 1, blur: 2, color: Qt.rgba(0,0,0,.3) }, { y: 4, blur: 14, color: Qt.rgba(0,0,0,.25) }] : [{ y: 1, blur: 2, color: shadowTint(.08) }, { y: 4, blur: 14, color: shadowTint(.08) }]
    readonly property var shadow2: dark ? [{ y: 2, blur: 6, color: Qt.rgba(0,0,0,.35) }, { y: 14, blur: 40, color: Qt.rgba(0,0,0,.45) }] : [{ y: 2, blur: 6, color: shadowTint(.1) }, { y: 14, blur: 40, color: shadowTint(.18) }]
    readonly property var shadow3: dark ? [{ y: 4, blur: 12, color: Qt.rgba(0,0,0,.4) }, { y: 28, blur: 80, color: Qt.rgba(0,0,0,.62) }] : [{ y: 4, blur: 12, color: shadowTint(.12) }, { y: 28, blur: 80, color: shadowTint(.32) }]
    readonly property var switchKnobShadow: [{ y: 1, blur: 3, color: Qt.rgba(0,0,0,.3) }]
    readonly property var sliderKnobShadow: [{ y: 1, blur: 4, color: Qt.rgba(0,0,0,.25) }]
    function shadowTint(alpha) { return Qt.rgba(10/255,40/255,48/255,alpha) }
}
