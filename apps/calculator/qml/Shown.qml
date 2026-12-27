import QtQuick
import QtQuick.Templates as T
import Orla

// What was written, and what comes out of it. A click copies the result.
T.AbstractButton {
    id: root

    required property string written
    required property string result

    readonly property real writtenHeight: Math.max(Theme.calcWrittenLeast, Theme.f3 * Theme.pageLeading)
    readonly property real room: height - topPadding - bottomPadding - writtenHeight
    // The size of the design for so many letters, unless large letters would not leave room for all of them.
    readonly property real resultSize: {
        const usual = result.length > 16 ? 24 : result.length > 11 ? 32 : 46
        const fitting = metrics.font.pixelSize * availableWidth / Math.max(1, metrics.advanceWidth)
        return Math.min(usual * Theme.textFactor, fitting, room)
    }

    leftPadding: Theme.calcShownSidePadding
    rightPadding: Theme.calcShownSidePadding
    topPadding: Theme.calcShownPadding
    bottomPadding: Theme.calcShownPadding
    focusPolicy: Qt.TabFocus
    text: result
    Accessible.role: Accessible.Button
    Accessible.name: written === "" ? result : qsTr("%1, result %2").arg(written).arg(result)
    Accessible.description: qsTr("Copy the result")
    Accessible.onPressAction: click()

    TextMetrics {
        id: metrics

        text: root.result
        font.family: Theme.fontFamily
        font.weight: 350
        font.pixelSize: 100
        font.letterSpacing: 100 * Theme.calcResultSpacing
        font.features: ({ "tnum": 1 })
    }
    background: Item {
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            controlRadius: Theme.calcKeyRadius
        }
    }
    contentItem: Item {
        Label {
            y: Math.round(answer.start - root.writtenHeight)
            width: parent.width
            text: root.written
            size: Theme.f3
            color: Theme.ink2
            tabularDigits: true
            horizontalAlignment: Text.AlignRight
            // The end of it is what is being written.
            elide: Text.ElideLeft
            Accessible.ignored: true
        }
        Label {
            id: answer

            readonly property real start: parent.height - Math.min(lineBox, root.room)

            y: Math.round(start)
            width: parent.width
            text: root.result
            size: root.resultSize
            weight: 350
            leading: Theme.calcResultLeading
            letterSpacing: Theme.calcResultSpacing
            tabularDigits: true
            horizontalAlignment: Text.AlignRight
            Accessible.ignored: true
        }
    }
}
