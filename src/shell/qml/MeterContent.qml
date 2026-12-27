import QtQuick
import Orla

// A value that a key or the wheel just changed: .osd of design/orla-kit.css.
Glass {
    id: root

    property string symbol: ""
    property string text: ""
    // Percent, or -1 when there is nothing to change.
    property int value: 0
    // The bar is full there. What is above 100 has another color.
    property int limit: 100
    property string unit: ""
    // Of the button that ends it. Without it there is none.
    property string stop: ""

    signal stopped()

    width: Theme.meterWidth
    height: Math.max(circle.height, words.height) + Theme.meterPadding + Theme.meterBottomPadding
    radius: Theme.meterRadius
    Accessible.role: Accessible.AlertMessage
    Accessible.name: value < 0 ? text : qsTr("%1, %2%").arg(text).arg(value)

    RoundSymbol {
        id: circle

        x: Theme.meterPadding
        y: Theme.meterPadding + (Math.max(height, words.height) - height) / 2
        width: Theme.meterCircle
        symbol: root.symbol
        on: true
    }
    Column {
        id: words

        x: circle.x + circle.width + Theme.meterPadding
        y: Theme.meterPadding + (Math.max(circle.height, height) - height) / 2
        width: parent.width - x - (stopper.visible ? parent.width - stopper.x + Theme.meterPadding : Theme.meterEndPadding)
        spacing: Theme.meterBarGap

        Item {
            width: parent.width
            height: name.height

            Label {
                id: name

                width: parent.width - (amount.visible ? amount.width + Theme.meterTextGap : 0)
                text: root.text
                weight: 600
                elide: Text.ElideRight
                Accessible.ignored: true
            }
            Label {
                id: amount

                visible: root.value >= 0
                x: parent.width - width
                text: root.value + root.unit
                color: Theme.ink2
                tabularDigits: true
                Accessible.ignored: true
            }
        }
        Rectangle {
            visible: root.value >= 0
            width: parent.width
            height: Theme.sliderTrackHeight
            radius: height / 2
            color: Theme.fill2

            Rectangle {
                width: parent.width * Math.max(0, Math.min(root.limit, root.value)) / root.limit
                height: parent.height
                radius: parent.radius
                color: Theme.accent
            }
            Rectangle {
                visible: root.limit > 100 && root.value > 100
                x: parent.width * 100 / root.limit
                width: parent.width * Math.min(root.limit, root.value) / root.limit - x
                height: parent.height
                topRightRadius: parent.radius
                bottomRightRadius: parent.radius
                color: Theme.danger
            }
            Rectangle {
                visible: root.limit > 100
                x: parent.width * 100 / root.limit - width / 2
                y: (parent.height - height) / 2
                width: Theme.sliderMarkWidth
                height: Theme.sliderMarkHeight
                radius: width / 2
                color: Theme.ink3
            }
        }
    }
    IconButton {
        id: stopper

        visible: root.stop !== ""
        x: parent.width - width - Theme.meterPadding
        anchors.verticalCenter: circle.verticalCenter
        focusPolicy: Qt.StrongFocus
        symbol: "x"
        text: root.stop
        onClicked: root.stopped()
    }
}
