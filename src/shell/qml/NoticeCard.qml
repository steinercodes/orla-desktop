import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Notices
import Orla.Services

// A notice that just arrived: .tn of design/orla-kit.css.
Item {
    id: root

    required property notice entry
    // A longer text goes on in the list.
    readonly property int mostLines: 4

    signal opened()
    signal dismissed()
    signal chosen(action: string)

    // For TextColumn.
    property real offset: 0
    readonly property real exactHeight: Math.max(words.exactHeight, Theme.noticeIconSize) + 2 * Theme.noticePadding

    implicitWidth: Theme.noticeWidth
    implicitHeight: Math.round(offset + exactHeight)
    transform: Translate { id: shift }
    Accessible.role: Accessible.Notification
    Accessible.name: NoticeNames.spoken(entry)

    ParallelAnimation {
        running: Theme.motionEnabled

        NumberAnimation {
            target: root
            property: "opacity"
            from: 0
            to: 1
            duration: Theme.noticeDuration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Theme.easingCurve
        }
        NumberAnimation {
            target: shift
            property: "y"
            from: Theme.noticeRise
            to: 0
            duration: Theme.noticeDuration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Theme.easingCurve
        }
    }
    Glass {
        anchors.fill: parent
        radius: Theme.noticeRadius
        density: Theme.noticeDensity
    }
    // All of it but its buttons, so that nobody has to aim at the text.
    T.AbstractButton {
        id: whole

        anchors.fill: parent
        text: qsTr("Open")
        Accessible.name: text
        onClicked: root.opened()
        background: Item {
            FocusRing {
                byKeyboard: whole.visualFocus
                focused: whole.activeFocus
                inset: true
                controlRadius: Theme.noticeRadius
            }
        }
    }
    NoticeIcon {
        x: Theme.noticePadding
        y: Theme.noticePadding
        entry: root.entry
    }
    TextColumn {
        id: words

        offset: root.offset
        x: Theme.noticePadding + Theme.noticeIconSize + Theme.noticeGap
        y: Theme.noticePadding
        width: close.x - Theme.noticeGap - x

        Label {
            width: parent.width
            text: root.entry.title
            weight: 650
            leading: Theme.noticeTitleLeading
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            Accessible.ignored: true
        }
        Label {
            visible: text !== ""
            width: parent.width
            text: root.entry.body
            color: Theme.ink2
            leading: Theme.noticeLeading
            wrapMode: Text.Wrap
            maximumLineCount: root.mostLines
            elide: Text.ElideRight
            Accessible.ignored: true
        }
        NoticeButtons {
            width: parent.width
            topPadding: Theme.noticeTimeGap
            actions: root.entry.actions
            onChosen: action => root.chosen(action)
        }
    }
    IconButton {
        id: close

        x: parent.width - width - Theme.noticePadding
        y: Theme.noticePadding
        implicitWidth: Theme.noticeCloseSize
        implicitHeight: Theme.noticeCloseSize
        symbol: "x"
        symbolSize: Theme.smallIconSize
        text: qsTr("Dismiss")
        onClicked: root.dismissed()
    }
}
