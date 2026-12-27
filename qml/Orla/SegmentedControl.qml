pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T

// .seg in design/orla-kit.css: one choice among a few. Tab reaches the current one and the arrows change it.
FocusScope {
    id: root

    property var options: []
    // One for each option, in the place of its text, which is then its name for assistive programs: .seg.sm.
    property var symbols: []
    // Before the text, while there is room for all of them.
    property bool symbolsWithText: false
    // The options are pages: tabs for assistive programs.
    property bool pages: false
    property int currentIndex: 0
    // With less than it needs, the last ones go to another line.
    property real maximumWidth: Infinity
    // The name of the group for assistive programs, always needed.
    property string label: ""

    // Only for changes made by the person.
    signal activated(int index)

    function choose(index) {
        if (index < 0 || index >= options.length) {
            return
        }
        segments.itemAt(index).forceActiveFocus(Qt.TabFocusReason)
        if (index !== currentIndex) {
            currentIndex = index
            activated(index)
        }
    }

    implicitWidth: Math.round(row.width + 2 * Theme.segmentedPadding)
    implicitHeight: row.height + 2 * Theme.segmentedPadding
    opacity: enabled ? 1 : Theme.disabledOpacity
    layer.enabled: !enabled
    Accessible.role: pages ? Accessible.PageTabList : Accessible.Grouping
    Accessible.name: label

    Rectangle {
        anchors.fill: parent
        radius: Theme.segmentedRadius
        color: Theme.fill

        InnerLine { visible: Theme.highContrast }
    }
    Flow {
        id: row

        // The segments that are already there: a Loader may make them one at a time.
        property int made: 0
        readonly property bool showsBoth: {
            let sum = 0
            for (let i = 0; i < made; ++i) {
                sum += ((segments.itemAt(i) as Segment)?.widthOfBoth ?? 0) + (i > 0 ? spacing : 0)
            }
            return root.symbolsWithText && sum <= root.maximumWidth - 2 * Theme.segmentedPadding
        }
        readonly property real needed: {
            let sum = 0
            for (let i = 0; i < made; ++i) {
                sum += (segments.itemAt(i)?.implicitWidth ?? 0) + (i > 0 ? spacing : 0)
            }
            return sum
        }

        x: Theme.segmentedPadding
        y: Theme.segmentedPadding
        // A little more, or the rounding could send the last one to another line.
        width: Math.min(needed + .01, root.maximumWidth - 2 * Theme.segmentedPadding)
        spacing: Theme.segmentedSpacing

        Repeater {
            id: segments

            model: root.options
            onItemAdded: ++row.made
            onItemRemoved: --row.made

            Segment {}
        }
    }

    component Segment: T.AbstractButton {
        id: segment

        required property int index
        // The ring is not hidden behind the next option.
        z: activeFocus ? 1 : 0
        required property string modelData
        readonly property bool current: index === root.currentIndex

        readonly property string symbol: root.symbols[index] ?? ""
        readonly property bool isSmall: symbol !== "" && !root.symbolsWithText
        readonly property bool hasBoth: symbol !== "" && row.showsBoth
        readonly property real symbolSpace: Theme.smallIconSize + Theme.segmentGap
        readonly property real widthOfBoth: words.implicitWidth + symbolSpace + 2 * Theme.segmentPadding

        implicitWidth: isSmall ? Theme.smallSegmentWidth : hasBoth ? widthOfBoth : words.implicitWidth + 2 * Theme.segmentPadding
        implicitHeight: isSmall ? Theme.smallSegmentHeight : Theme.segmentHeight
        padding: 0
        hoverEnabled: true
        focus: current
        focusPolicy: Qt.StrongFocus
        activeFocusOnTab: current
        text: modelData
        checkable: true
        autoExclusive: true
        Accessible.role: root.pages ? Accessible.PageTab : Accessible.RadioButton
        Accessible.name: text
        Accessible.selectable: root.pages
        Accessible.selected: root.pages && current
        Accessible.onPressAction: click()

        // A binding on the property itself would not survive the first click.
        Binding { segment.checked: segment.current }
        onClicked: {
            if (!current) {
                root.currentIndex = index
                root.activated(index)
            }
        }
        Keys.onLeftPressed: root.choose(index - 1)
        Keys.onRightPressed: root.choose(index + 1)

        background: Rectangle {
            radius: Theme.segmentRadius
            color: segment.current ? Theme.raised : Qt.alpha(Theme.raised, 0)

            LayeredShadow {
                z: -1
                radius: Theme.segmentRadius
                layers: segment.current ? Theme.shadow1 : []
            }
            InnerLine { visible: segment.current && Theme.highContrast }
            Behavior on color {
                enabled: Theme.motionEnabled
                ColorTransition {}
            }
            FocusRing {
                byKeyboard: segment.visualFocus
                focused: segment.activeFocus
                controlRadius: Theme.segmentRadius
            }
        }
        contentItem: Item {
            readonly property color ink: segment.current || segment.hovered ? Theme.ink : Theme.ink2

            Label {
                id: words

                x: segment.hasBoth ? Theme.segmentPadding + segment.symbolSpace : 0
                width: segment.hasBoth ? implicitWidth : parent.width
                height: parent.height
                text: segment.isSmall ? "" : segment.text
                horizontalAlignment: Text.AlignHCenter
                color: parent.ink
                weight: segment.current ? 600 : 400
                Accessible.ignored: true
            }
            Icon {
                x: segment.hasBoth ? Theme.segmentPadding : (parent.width - width) / 2
                anchors.verticalCenter: parent.verticalCenter
                visible: segment.isSmall || segment.hasBoth
                name: segment.symbol
                iconSize: Theme.smallIconSize
                iconColor: parent.ink
            }
        }
    }
}
