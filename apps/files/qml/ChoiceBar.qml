pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Files

// Under the files of a choice: the name to save with, what else the program wants to know, which files it takes, and the
// two answers. As high as .bar of design/orla-kit.css, for each line of it.
FocusScope {
    id: root

    required property FileChoice choice
    // Where the answer is, in a few words.
    property string where: ""

    readonly property var request: choice.request
    readonly property bool names: request.kind === "save"
    readonly property int margin: (Theme.toolBarHeight - Theme.controlHeight) / 2
    // The filter has its own line when it does not fit beside of the buttons.
    readonly property real leftRoom: width - 2 * Theme.footPadding - answers.width - Theme.footGap
    readonly property bool stacked: filters.visible && filters.implicitWidth > leftRoom

    signal accepted()
    // The person is writing another name than the one of a file that is there.
    signal renamed()
    signal listWanted(button: Item, lines: var)

    // As a person changes it: without what tells the type.
    function writeName() {
        name.forceActiveFocus(Qt.TabFocusReason)
        name.select(0, FileTexts.lengthOfBase(name.text))
    }

    implicitHeight: 1 + 2 * margin + lines.height

    // As high as the controls beside of it.
    component Word: Item {
        id: word

        property alias text: words.text
        property alias color: words.color

        implicitWidth: words.implicitWidth
        height: Theme.controlHeight
        Accessible.role: Accessible.StaticText
        Accessible.name: words.text

        Label {
            id: words

            anchors.verticalCenter: parent.verticalCenter
            width: word.width
            color: Theme.ink2
            elide: Text.ElideRight
            Accessible.ignored: true
        }
    }

    Rectangle {
        width: parent.width
        height: 1
        color: Theme.line
    }
    Column {
        id: lines

        x: Theme.footPadding
        y: 1 + root.margin
        width: parent.width - 2 * x
        spacing: Theme.buttonGap

        Item {
            width: parent.width
            height: Theme.controlHeight
            visible: root.names

            Word {
                id: caption

                text: qsTr("Name")
                Accessible.ignored: true
            }
            TextField {
                id: name

                x: caption.width + Theme.footGap
                width: parent.width - x
                focus: root.names
                label: qsTr("Name of the file")
                maximumLength: 255
                onEdited: {
                    root.choice.name = text
                    root.renamed()
                }
                onAccepted: root.accepted()
                // It is not also one for the files.
                Keys.onReturnPressed: event => event.accepted = true
                Keys.onEnterPressed: event => event.accepted = true

                Binding { name.text: root.choice.name }
            }
        }
        Flow {
            width: parent.width
            visible: root.choice.options.length > 0
            spacing: Theme.footGap

            Repeater {
                model: root.choice.options.length

                Row {
                    id: option

                    required property int index
                    readonly property var subject: root.choice.options[index]
                    readonly property bool isMark: (subject?.values.length ?? 0) === 0

                    spacing: Theme.buttonGap

                    Switch {
                        id: mark

                        anchors.verticalCenter: parent.verticalCenter
                        visible: option.isMark
                        text: option.subject?.label ?? ""
                        onToggled: root.choice.setOption(option.index, checked ? "true" : "false")

                        Binding { mark.checked: option.subject?.value === "true" }
                    }
                    Word {
                        width: Math.min(implicitWidth, lines.width - (option.isMark ? mark.width : list.width) - Theme.buttonGap)
                        text: option.subject?.label ?? ""
                        Accessible.ignored: true
                    }
                    SelectButton {
                        id: list

                        visible: !option.isMark
                        label: option.subject?.label ?? ""
                        text: option.subject?.labels[option.subject.values.indexOf(option.subject.value)] ?? ""
                        onAsked: root.listWanted(this, option.subject.values.map((value, index) => ({ label: option.subject.labels[index],
                            checked: value === option.subject.value, run: () => root.choice.setOption(option.index, value) })))
                    }
                }
            }
        }
        Item {
            width: parent.width
            height: Theme.controlHeight + (root.stacked ? Theme.buttonGap + Theme.controlHeight : 0)

            SelectButton {
                id: filters

                visible: root.choice.filterNames.length > 1
                label: qsTr("Files that appear")
                text: root.choice.filterNames[root.choice.filterIndex] ?? ""
                width: Math.min(implicitWidth, parent.width)
                onAsked: root.listWanted(this, root.choice.filterNames.map((one, index) => ({ label: one, checked: index === root.choice.filterIndex,
                    run: () => root.choice.filterIndex = index })))
            }
            Word {
                x: filters.visible && !root.stacked ? filters.width + Theme.footGap : 0
                y: parent.height - height
                width: root.leftRoom - x
                visible: width > height
                text: root.choice.closed ? qsTr("You cannot save in this folder") : root.where
                color: root.choice.closed ? Theme.danger : Theme.ink3
                Accessible.role: root.choice.closed ? Accessible.AlertMessage : Accessible.StaticText
            }
            Row {
                id: answers

                x: parent.width - width
                y: parent.height - height
                spacing: Theme.dialogButtonGap

                Button {
                    text: qsTr("Cancel")
                    onClicked: root.choice.cancel()
                }
                Button {
                    primary: true
                    enabled: root.choice.ready
                    text: root.choice.enters ? qsTr("Open")
                        : root.request.acceptText !== "" ? root.request.acceptText
                        : root.request.kind === "file" ? qsTr("Open") : root.request.kind === "folder" ? qsTr("Choose") : qsTr("Save")
                    onClicked: root.accepted()
                }
            }
        }
    }
}
