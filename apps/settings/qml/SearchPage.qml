pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.App

// What a search found, from every section: "found" of design/Ajustes.dc.html.
Page {
    id: root

    required property string search
    // Each is { title, where, symbol, section, row }.
    required property var results

    signal chosen(result: var, byKeyboard: bool)

    PageTitle {
        width: parent.width
        title: qsTr("Results")
        note: qsTr("Settings with “%1”").arg(root.search)
    }
    SettingsGroup {
        width: parent.width
        visible: root.results.length > 0
        label: qsTr("Results")

        Repeater {
            model: Count { wanted: root.results.length }

            T.AbstractButton {
                id: result

                required property int index
                // The time is one of them, and changes each second.
                readonly property var found: root.results[index]

                width: parent?.width ?? 0
                implicitHeight: line.implicitHeight
                hoverEnabled: true
                text: found?.title ?? ""
                Accessible.name: text
                Accessible.description: found?.where ?? ""
                onClicked: root.chosen(found, visualFocus)
                Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
                Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

                background: FocusRing {
                    byKeyboard: result.visualFocus
                    focused: result.activeFocus
                    square: true
                }
                contentItem: Item {
                    SettingsRow {
                        id: line

                        title: result.text
                        note: result.found?.where ?? ""
                        symbol: result.found?.symbol ?? ""
                        last: result.index === root.results.length - 1

                        Icon {
                            name: "right"
                            iconSize: Theme.smallIconSize
                            iconColor: Theme.ink
                        }
                    }
                }
            }
        }
    }
    Column {
        visible: root.results.length === 0
        width: parent.width
        topPadding: Theme.emptyPadding
        bottomPadding: Theme.emptyPadding
        spacing: Theme.emptySpacing

        Label {
            width: parent.width
            text: qsTr("No setting with this name")
            size: Theme.f3
            weight: 600
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            Accessible.role: Accessible.AlertMessage
        }
        Label {
            width: parent.width
            text: qsTr("Try a shorter word, such as dock or theme.")
            color: Theme.ink3
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
        }
    }
}
