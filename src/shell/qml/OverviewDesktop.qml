pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Settings
import Orla.Shell

// A virtual desktop in the strip of the overview, with its wallpaper and where its windows are: .ovd of
// design/orla-kit.css.
Item {
    id: root

    required property desktopCell entry
    required property size miniature
    required property string wallpaper
    property bool removable: true
    // A window over it would come here.
    property bool aimedAt: false
    property bool edited: false
    readonly property alias button: main

    signal chosen()
    signal removalRequested()
    signal renameRequested()
    // The new name, or an empty one when the person gave up.
    signal renamed(name: string)
    signal menuRequested(point: point)

    implicitWidth: Math.max(miniature.width, nameButton.visible ? nameButton.width : 0)
    implicitHeight: miniature.height + Theme.overviewNameGap + Theme.overviewNameHeight
    scale: aimedAt ? Theme.overviewDropScale : 1
    transformOrigin: Item.Center

    Behavior on scale {
        enabled: Theme.motionEnabled
        NumberAnimation {
            duration: Theme.liftDuration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Theme.easingCurve
        }
    }
    HoverHandler { id: over }
    T.AbstractButton {
        id: main

        x: (root.width - width) / 2
        y: hovered && !root.aimedAt ? -Theme.overviewDesktopLift : 0
        width: root.miniature.width
        height: root.miniature.height
        hoverEnabled: true
        focusPolicy: Qt.StrongFocus
        text: root.entry.name
        Accessible.role: Accessible.RadioButton
        Accessible.name: qsTr("Go to %1").arg(text)
        checkable: true
        checked: root.entry.current
        onClicked: {
            checked = Qt.binding(() => root.entry.current)
            root.chosen()
        }
        Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
        Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }
        Keys.onDeletePressed: root.removalRequested()
        Keys.onMenuPressed: {
            focusReason = Qt.TabFocusReason
            root.menuRequested(mapToItem(root, width / 2, height / 2))
        }
        Keys.onPressed: event => {
            event.accepted = event.key === Qt.Key_F2
            if (event.accepted) {
                root.renameRequested()
            }
        }

        Behavior on y {
            enabled: Theme.motionEnabled
            NumberAnimation {
                duration: Theme.fadeDuration
                easing.type: Easing.BezierSpline
                easing.bezierCurve: Theme.easingCurve
            }
        }
        TapHandler {
            acceptedButtons: Qt.RightButton
            onTapped: eventPoint => root.menuRequested(main.mapToItem(root, eventPoint.position))
        }

        OuterShadow {
            layers: root.entry.current ? Theme.overviewCurrentShadow : Theme.overviewDesktopShadow
            radius: Theme.overviewDesktopRadius
        }
        RoundedClip {
            anchors.fill: parent
            radius: Theme.overviewDesktopRadius

            Image {
                anchors.fill: parent
                source: Wallpapers.picture(root.wallpaper, Theme.dark)
                sourceSize.width: Math.ceil(root.miniature.width * Screen.devicePixelRatio * 2)
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                mipmap: true
            }
            Repeater {
                model: root.entry.windows

                Rectangle {
                    id: mark

                    required property windowMark modelData

                    x: modelData.area.x
                    y: modelData.area.y
                    width: modelData.area.width
                    height: modelData.area.height
                    radius: Theme.overviewMarkRadius
                    color: Theme.overviewMark

                    OuterShadow {
                        z: -1
                        layers: Theme.overviewMarkShadow
                        radius: mark.radius
                    }
                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: -1
                        radius: mark.radius + 1
                        color: "transparent"
                        border.width: 1
                        border.color: Theme.overviewMarkLine
                    }
                    AppEntryIcon {
                        anchors.centerIn: parent
                        visible: mark.width > 0
                        entry: mark.modelData.application
                        iconSize: mark.modelData.iconSize
                    }
                }
            }
        }
        // The rings of the box-shadow, which are outside.
        component Ring: Rectangle {
            property int distance: 0

            anchors.fill: parent
            anchors.margins: -border.width - distance
            radius: Theme.overviewDesktopRadius + border.width + distance
            color: "transparent"
        }
        Ring {
            visible: !root.aimedAt
            border.width: root.entry.current ? Theme.overviewCurrentLine : 1
            border.color: root.entry.current ? Theme.overviewInk : Theme.overviewDesktopLine
        }
        Ring {
            visible: root.aimedAt
            border.width: Theme.overviewDropLine
            border.color: Theme.accent
        }
        Ring {
            visible: root.aimedAt
            distance: Theme.overviewDropLine
            border.width: Theme.overviewDropLine
            border.color: Theme.overviewDropOuterLine
        }
        FocusRing {
            anchors.margins: -margin - (root.entry.current ? Theme.overviewCurrentLine : 0)
            byKeyboard: main.visualFocus
            focused: main.activeFocus
            controlRadius: Theme.overviewDesktopRadius + (root.entry.current ? Theme.overviewCurrentLine : 0)
            line: Theme.overviewInk
        }
    }
    RoundButton {
        x: root.width + Theme.roundButtonOffset - width
        y: -Theme.roundButtonOffset
        visible: root.removable
        shown: over.hovered && !root.aimedAt
        text: qsTr("Remove %1").arg(root.entry.name)
        onClicked: root.removalRequested()
    }
    T.AbstractButton {
        id: nameButton

        visible: !root.edited
        anchors.horizontalCenter: parent.horizontalCenter
        y: root.miniature.height + Theme.overviewNameGap
        width: Math.min(Theme.overviewNameMaximumWidth, implicitContentWidth + 2 * Theme.overviewNamePadding)
        height: Theme.overviewNameHeight
        hoverEnabled: true
        focusPolicy: Qt.StrongFocus
        text: root.entry.name
        Accessible.name: qsTr("Rename %1").arg(text)
        onClicked: root.renameRequested()
        Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
        Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

        background: Rectangle {
            radius: Theme.overviewNameRadius
            color: nameButton.hovered ? Theme.overviewNameFill : Qt.alpha(Theme.overviewNameFill, 0)

            FocusRing {
                byKeyboard: nameButton.visualFocus
                focused: nameButton.activeFocus
                controlRadius: Theme.overviewNameRadius
                line: Theme.overviewInk
            }
        }
        contentItem: Item {
            implicitWidth: written.implicitWidth + Theme.overviewNameSpacing + pencil.width

            ShadedLabel {
                id: written

                x: Theme.overviewNamePadding
                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(implicitWidth, nameButton.width - 2 * x - Theme.overviewNameSpacing - pencil.width)
                text: nameButton.text
                shade: nameButton.hovered ? Theme.textShadeOverFill : Theme.textShade
                weight: 600
                elide: Text.ElideRight
                Accessible.ignored: true
            }
            Icon {
                id: pencil

                x: written.x + written.width + Theme.overviewNameSpacing
                anchors.verticalCenter: parent.verticalCenter
                name: "edit"
                iconSize: Theme.smallIconSize
                iconColor: Theme.overviewInk
                opacity: nameButton.hovered || nameButton.visualFocus ? Theme.overviewPencilOpacity : 0

                Behavior on opacity {
                    enabled: Theme.motionEnabled
                    NumberAnimation { duration: Theme.swatchDuration }
                }
            }
        }
    }
    Loader {
        active: root.edited
        y: nameButton.y
        width: root.width

        sourceComponent: TextField {
            property bool done: false

            function finish(text) {
                if (!done) {
                    done = true
                    root.renamed(text)
                }
            }

            small: true
            label: qsTr("Name of the desktop")
            text: root.entry.name
            // As in the prototype, and as in the settings.
            maximumLength: 24
            Component.onCompleted: {
                forceActiveFocus()
                selectAll()
            }
            // As in the prototype, going elsewhere keeps the new name.
            onActiveFocusChanged: {
                if (!activeFocus) {
                    finish(text)
                }
            }
            onAccepted: finish(text)
            Keys.onEscapePressed: finish("")
        }
    }
}
