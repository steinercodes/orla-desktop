import QtQuick

// Text at the exact sizes of design/orla-kit.css. Qt rounds the size of a font to whole pixels, which makes 13.5 px text
// 4% wider, so the text is laid out at about twice the size and drawn reduced.
Item {
    id: root

    property alias text: words.text
    property real size: Theme.f2
    property int weight: 400
    property color color: Theme.ink
    // Line height, as a multiple of the size.
    property real leading: Theme.pageLeading
    // In multiples of the size, like the em unit.
    property real letterSpacing: 0
    // Digits with the same width, for clocks and values that change.
    property bool tabularDigits: false
    property bool fixedWidth: false
    property alias underline: words.font.underline
    property alias elide: words.elide
    property alias wrapMode: words.wrapMode
    property alias maximumLineCount: words.maximumLineCount
    property alias horizontalAlignment: words.horizontalAlignment
    readonly property alias truncated: words.truncated
    readonly property alias lineCount: words.lineCount
    // Of the longest line, also when it is wider than this item.
    readonly property real drawnWidth: words.contentWidth * reduction

    readonly property int renderedSize: Math.max(1, Math.round(size * 2))
    readonly property real reduction: size / renderedSize
    readonly property real lineBox: size * leading
    // For TextColumn. This item itself ends on a whole pixel.
    readonly property real exactHeight: words.lineCount * lineBox
    // The first baseline, on whole pixels as Firefox computes it: ascent and descent are rounded on their own, and then where
    // the text comes to stand.
    readonly property int firstBaseline: {
        const ascent = Math.round(metrics.ascent * reduction)
        const descent = Math.round(metrics.descent * reduction)
        return Math.round(ascent + (lineBox - ascent - descent) / 2)
    }

    // In steps of 1/64, as in browsers: with the plain product, rounding could cut a text that just fits.
    implicitWidth: Math.ceil(words.implicitWidth * reduction * 64) / 64
    implicitHeight: Math.round(exactHeight)
    baselineOffset: words.y + words.baselineOffset * reduction
    Accessible.role: Accessible.StaticText
    Accessible.name: text

    Text {
        id: words

        width: root.width / root.reduction
        y: root.firstBaseline - words.baselineOffset * root.reduction + Math.round((root.height - root.implicitHeight) / 2)
        scale: root.reduction
        transformOrigin: Item.TopLeft
        Accessible.ignored: true
        textFormat: Text.PlainText
        color: root.color
        font.family: root.fixedWidth ? Theme.monoFontFamily : Theme.fontFamily
        font.pixelSize: root.renderedSize
        font.weight: root.fixedWidth || Theme.fontHasAxes ? Font.Normal : root.weight
        font.variableAxes: ({
                wght: root.weight
            })
        font.letterSpacing: root.letterSpacing * root.renderedSize
        font.hintingPreference: Font.PreferNoHinting
        // calt raises the colon between digits, which browsers do not do here.
        font.features: root.tabularDigits ? ({
                tnum: 1,
                calt: 0
            }) : ({})
        lineHeight: root.lineBox / root.reduction
        lineHeightMode: Text.FixedHeight

        FontMetrics {
            id: metrics

            font: words.font
        }
    }
}
