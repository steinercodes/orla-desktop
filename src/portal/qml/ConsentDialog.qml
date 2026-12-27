pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Orla
import Orla.Portal

// The dialog of design/Main.dc.html with what an application asks for. To refuse is always the easy way out.
FocusScope {
    id: root

    required property ConsentQueue consent
    required property Choices choices
    property real maximumHeight: Infinity

    readonly property bool chooses: consent.offersMonitors || consent.offersWindows || consent.offersApplications
    property string chosen: ""

    // Nothing of the last question stays.
    function begin() {
        chosen = ""
        list.contentY = 0
        body.firstButton.forceActiveFocus(Qt.TabFocusReason)
    }
    function reveal(item) {
        const top = item.mapToItem(sections, 0, 0).y
        list.contentY = Math.max(top + item.height - list.height, Math.min(list.contentY, top))
    }

    implicitWidth: Theme.dialogWidth
    implicitHeight: Math.min(maximumHeight, body.implicitHeight + 2 * Theme.dialogPadding)
    Accessible.role: Accessible.Dialog
    Accessible.name: consent.title
    Accessible.description: consent.body
    Keys.onEscapePressed: consent.dismiss()

    // A click between two controls is not one outside of the question.
    MouseArea { anchors.fill: parent }
    DialogCard { anchors.fill: parent }
    DialogBody {
        id: body

        x: Theme.dialogPadding
        y: Theme.dialogPadding
        width: parent.width - 2 * x
        height: parent.height - 2 * y
        title: root.consent.title
        text: root.consent.body
        confirmation: root.consent.offersApplications && root.consent.applicationCount === 0 ? "" : root.consent.acceptText
        refusal: root.consent.rejectText
        cautious: true
        ready: root.consent.acceptReady && (!root.chooses || root.chosen !== "")
        asks: root.chooses
        onCanceled: root.consent.reject()
        onConfirmed: root.consent.accept(root.chosen, root.Window.window)

        Flickable {
            id: list

            objectName: "choices"
            Layout.fillWidth: true
            // Only this part gives way when the dialog is too high.
            Layout.fillHeight: true
            Layout.preferredHeight: contentHeight
            Layout.minimumHeight: Math.min(contentHeight, 2 * Theme.sideItemHeight)
            contentHeight: sections.implicitHeight
            boundsBehavior: Flickable.StopAtBounds
            clip: true
            ScrollBar.vertical: ScrollBar { near: hover.hovered }

            HoverHandler { id: hover }
            Column {
                id: sections

                width: list.width

                ChoiceSection {
                    width: parent.width
                    visible: root.consent.offersMonitors
                    title: qsTr("Monitors")
                    symbol: "screen"
                    choices: root.choices.monitors
                    chosen: root.chosen
                    onPicked: id => root.chosen = id
                    onReached: item => root.reveal(item)
                }
                ChoiceSection {
                    width: parent.width
                    visible: root.consent.offersWindows
                    title: qsTr("Windows")
                    choices: root.choices.windows
                    chosen: root.chosen
                    onPicked: id => root.chosen = id
                    onReached: item => root.reveal(item)
                }
                ChoiceSection {
                    width: parent.width
                    visible: root.consent.offersApplications
                    title: qsTr("Applications")
                    choices: root.consent.applications
                    chosen: root.chosen
                    onPicked: id => root.chosen = id
                    onReached: item => root.reveal(item)
                }
            }
        }
    }
}
