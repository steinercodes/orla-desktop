import QtQuick
import Orla
import Orla.Shell

// The first and the last page of the welcome: a few words over the horizon, and the buttons in the water.
FocusScope {
    id: root

    required property string title
    required property string note
    // Above the title.
    property string greeting: ""
    property string action: ""
    // Something else that the person may do.
    property string other: ""
    property bool here: false
    // The words wait for the drawing.
    readonly property int wait: Theme.welcomeMarkOrders

    signal acted()
    signal otherwise()

    function takeFocus() {
        main.forceActiveFocus(Qt.TabFocusReason)
    }

    visible: here || leaving.running
    enabled: here
    onHereChanged: {
        if (here) {
            mark.draw()
        } else {
            leaving.restart()
        }
    }
    Component.onCompleted: {
        if (here) {
            mark.draw()
        }
    }

    // For as long as the parts take to go.
    Timer {
        id: leaving

        interval: Theme.quickDuration
    }
    Column {
        id: words

        // Over the horizon, or as high as it has to be.
        y: Math.max(Theme.welcomeMargin, Math.round(root.height * Theme.welcomeWordsPlace - height / 2))
        width: parent.width

        WelcomeMark {
            id: mark

            anchors.horizontalCenter: parent.horizontalCenter
            opacity: root.here ? 1 : 0

            Behavior on opacity {
                enabled: Theme.motionEnabled
                NumberAnimation { duration: Theme.quickDuration }
            }
        }
        Item { width: 1; height: Theme.welcomeMarkGap }
        WelcomeRise {
            width: parent.width
            visible: root.greeting !== ""
            shown: root.here
            order: root.wait

            Label {
                width: words.width
                text: root.greeting
                size: Theme.f4
                weight: 550
                color: Theme.lockInk
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
            }
        }
        WelcomeRise {
            width: parent.width
            shown: root.here
            order: root.wait + 1

            Label {
                x: Theme.welcomeMargin
                width: words.width - 2 * x
                text: root.title
                size: Theme.welcomeTitleSize
                weight: 700
                letterSpacing: -.035
                leading: 1.12
                color: Theme.lockInk
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                Accessible.role: Accessible.Heading
            }
        }
        Item { width: 1; height: Theme.welcomeNoteGap }
        WelcomeRise {
            width: parent.width
            shown: root.here
            order: root.wait + 2

            Label {
                x: (words.width - width) / 2
                width: Math.min(words.width - 2 * Theme.welcomeMargin, Theme.welcomeNoteWidth * Theme.textFactor)
                text: root.note
                size: Theme.f4
                leading: 1.4
                color: Theme.lockInk
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
            }
        }
    }
    WelcomeRise {
        x: Math.round((root.width - width) / 2)
        y: Math.min(root.height - height - Theme.welcomeMargin, Math.max(words.y + words.height + Theme.welcomeMargin,
            Math.round(root.height * Theme.welcomeButtonsPlace - height / 2)))
        width: buttons.width
        height: buttons.height
        shown: root.here
        order: root.wait + 4

        Row {
            id: buttons

            spacing: Theme.welcomeButtonGap

            WelcomeButton {
                id: main

                focus: true
                primary: true
                text: root.action
                symbol: "right"
                Accessible.description: [root.greeting, root.title, root.note].filter(Boolean).join(". ")
                onClicked: root.acted()
            }
            WelcomeButton {
                visible: root.other !== ""
                text: root.other
                onClicked: root.otherwise()
            }
        }
    }
}
