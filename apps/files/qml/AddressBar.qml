pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Files
import Orla.Services

// Where the window is: each folder up to it, or its whole path to write another one. From design/Arquivos.dc.html.
FocusScope {
    id: root

    required property url folder
    // The disc of the folder, or undefined.
    property var drive
    // Whether files can be let go on a step.
    property bool takesFiles: true
    readonly property var steps: Places.steps(folder, drive?.folder ?? "", drive?.name ?? "")
    property bool writing: false

    signal chosen(url: url)
    // What a person wrote. Whoever gets it calls stop() when it leads somewhere.
    signal written(path: string)

    function write() {
        writer.text = Places.path(folder)
        writing = true
        writer.forceActiveFocus(Qt.ShortcutFocusReason)
        writer.selectAll()
    }
    function stop() {
        writing = false
    }

    implicitWidth: Theme.addressWidth
    implicitHeight: Theme.controlHeight
    onFolderChanged: stop()
    Accessible.role: Accessible.Grouping
    Accessible.name: qsTr("Address")

    Rectangle {
        id: field

        anchors.fill: parent
        radius: Theme.buttonRadius
        color: Theme.fill
        clip: true

        FocusRing {
            inset: true
            byKeyboard: root.writing && writer.activeFocus
            focused: root.writing && writer.activeFocus
            controlRadius: Theme.buttonRadius
        }
    }
    MouseArea {
        anchors.fill: parent
        enabled: !root.writing
        onClicked: root.write()
    }
    TextLine {
        id: writer

        visible: root.writing
        x: Theme.addressPadding + Theme.addressTextPadding
        roomWidth: root.width - 2 * x
        roomHeight: root.height
        focus: root.writing
        Accessible.name: qsTr("Address")
        onAccepted: root.written(text)
        onActiveFocusChanged: {
            if (!activeFocus && Window.active && !isInMenu) {
                root.stop()
            }
        }
        Keys.priority: Keys.AfterItem
        Keys.onPressed: event => {
            if (event.key === Qt.Key_Escape) {
                root.stop()
            }
            event.accepted = event.key !== Qt.Key_Tab && event.key !== Qt.Key_Backtab
        }
    }
    Row {
        id: names

        readonly property real room: root.width - 2 * Theme.addressPadding
        // Those that fit without a letter of them leave, from the first one on: "Folder above" still goes to them.
        readonly property var widths: {
            const wanted = root.steps.map((step, index) => (index === root.steps.length - 1 ? strong : plain).of(step.name) + 2 * Theme.crumbPadding)
            for (let first = 0; first < wanted.length; ++first) {
                const result = fit(wanted.slice(first))
                if (first === wanted.length - 1 || result.slice(0, -1).every(one => one >= 2 * Theme.crumbPadding + Theme.crumbLeast)) {
                    return [...wanted.slice(0, first).fill(0), ...result]
                }
            }
            return []
        }

        // How "flex: 0 6 auto" gives less to each one, and "flex: 0 1 auto" to the last: by the width of its text.
        function fit(wanted) {
            const separators = plain.of("/") * (wanted.length - 1)
            const least = 2 * Theme.crumbPadding
            let missing = wanted.reduce((sum, one) => sum + one, 0) + separators - room
            const result = wanted.slice()
            // Those that have nothing more to give leave it to the others.
            for (let round = 0; round < wanted.length && missing > .5; ++round) {
                const weights = result.map((one, index) => one <= least ? 0 : (wanted[index] - least) * (index === wanted.length - 1 ? 1 : 6))
                const all = weights.reduce((sum, one) => sum + one, 0)
                if (all === 0) {
                    break
                }
                const share = missing / all
                missing = 0
                weights.forEach((weight, index) => {
                    const less = result[index] - weight * share
                    if (weight > 0) {
                        result[index] = Math.max(least, less)
                        missing += Math.max(0, least - less)
                    }
                })
            }
            return result
        }

        visible: !root.writing
        x: Theme.addressPadding
        height: parent.height

        Repeater {
            model: root.steps

            Row {
                id: step

                required property int index
                required property var modelData
                readonly property bool isLast: index === root.steps.length - 1

                height: names.height
                visible: (names.widths[index] ?? 0) > 0

                T.AbstractButton {
                    id: crumb

                    anchors.verticalCenter: parent.verticalCenter
                    width: names.widths[step.index] ?? 0
                    height: Theme.crumbHeight
                    leftPadding: Theme.crumbPadding
                    rightPadding: Theme.crumbPadding
                    focusPolicy: Qt.StrongFocus
                    text: step.modelData.name
                    Accessible.name: text
                    Accessible.description: step.isLast ? qsTr("Open folder") : ""
                    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
                    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }
                    onClicked: root.chosen(step.modelData.url)

                    background: Item {
                        FolderDrop {
                            folder: !root.takesFiles || Places.same(step.modelData.url, Places.home) ? "" : step.modelData.url
                            radius: Theme.crumbRadius
                        }
                        FocusRing {
                            inset: true
                            byKeyboard: crumb.visualFocus
                            focused: crumb.activeFocus
                            controlRadius: Theme.crumbRadius
                        }
                    }
                    contentItem: Label {
                        text: crumb.text
                        weight: step.isLast ? 600 : 400
                        color: step.isLast ? Theme.ink : Theme.ink2
                        elide: Text.ElideRight
                        Accessible.ignored: true
                    }
                }
                Label {
                    visible: !step.isLast
                    height: parent.height
                    text: "/"
                    color: Theme.ink3
                    Accessible.ignored: true
                }
            }
        }
    }
    // As Label measures them: in the size at which it draws, reduced.
    component Measure: FontMetrics {
        property int weight: 400
        readonly property int renderedSize: Math.round(Theme.f2 * 2)

        function of(text) {
            return Math.ceil(advanceWidth(text) * Theme.f2 / renderedSize * 64) / 64
        }

        font.family: Theme.fontFamily
        font.pixelSize: renderedSize
        font.weight: Theme.fontHasAxes ? Font.Normal : weight
        font.variableAxes: ({
                wght: weight
            })
        font.hintingPreference: Font.PreferNoHinting
    }
    Measure { id: plain }
    Measure { id: strong; weight: 600 }
}
