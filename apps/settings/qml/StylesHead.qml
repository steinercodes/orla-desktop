pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.App
import Orla.Settings

// The styles of the design and the ones that the person saved, and the row that saves the arrangement of now.
Column {
    id: root

    spacing: Theme.pageSpacing

    // The arrows of the grid go to its card.
    component Choice: FocusScope {
        id: item

        required property string name
        required property string note
        required property arrangement arrangement
        required property int windowRadius
        required property bool chosen
        property bool own: false

        signal used()

        implicitHeight: card.implicitHeight

        StyleCard {
            id: card

            anchors.fill: parent
            focus: true
            text: item.name
            note: item.note
            arrangement: item.arrangement
            windowRadius: item.windowRadius
            endRoom: item.own ? Theme.removeButtonSize : 0
            checked: item.chosen
            onClicked: item.used()
        }
        IconButton {
            x: parent.width - width - Theme.removeButtonMargin
            y: parent.height - height - Theme.removeButtonBottom
            width: Theme.removeButtonSize
            height: Theme.removeButtonSize
            visible: item.own
            text: qsTr("Delete the style %1").arg(item.name)
            symbol: "trash"
            symbolSize: Theme.smallIconSize
            onClicked: {
                removal.name = item.name
                removal.open()
            }
        }
    }

    CardGrid {
        width: root.width
        minimumWidth: Theme.styleCardMinimumWidth
        Accessible.name: qsTr("Styles")

        Repeater {
            model: Styles.ids

            Choice {
                required property string modelData

                name: StyleNames.texts[modelData][0]
                note: StyleNames.texts[modelData][1]
                arrangement: Styles.arrangement(modelData)
                windowRadius: Styles.windowRadius(modelData)
                chosen: Desktop.style === modelData
                onUsed: Desktop.style = modelData
            }
        }
        Repeater {
            model: Desktop.ownStyles.length

            Choice {
                required property int index
                // Nothing while it is on its way out, after it was deleted.
                readonly property var style: Desktop.ownStyles[index] ?? null

                own: true
                name: style?.name ?? ""
                note: qsTr("Made by you")
                arrangement: style?.arrangement ?? Desktop.arrangement
                windowRadius: style?.windowRadius ?? Appearance.windowRadius
                chosen: Desktop.style === "" && Desktop.ownStyle === name
                onUsed: Desktop.ownStyle = name
            }
        }
    }
    SettingsGroup {
        width: root.width

        SettingsRow {
            title: StyleNames.inUse !== "" ? qsTr("Using %1").arg(StyleNames.inUse) : qsTr("Custom arrangement")
            note: StyleNames.inUse !== "" ? qsTr("Change the bar, the dock or the windows, and keep the result")
                : qsTr("Keep it to come back to it with a click")
            textWidth: 220

            Button {
                text: qsTr("Save as a style")
                symbol: "save"
                onClicked: {
                    const own = Desktop.ownStyles.length
                    field.text = own > 0 ? qsTr("My style %1").arg(own + 1) : qsTr("My style")
                    field.error = ""
                    saving.open()
                    field.selectAll()
                }
            }
        }
    }
    AppDialog {
        id: saving

        title: qsTr("Save this arrangement")
        text: qsTr("It appears together with the other styles.")
        ready: field.text.trim() !== ""
        onOpened: field.forceActiveFocus()
        onConfirmed: {
            const name = field.text.trim()
            if (Object.values(StyleNames.texts).some(texts => texts[0] === name)) {
                field.error = qsTr("One of the styles of Orla already has this name")
            } else if (Desktop.saveStyle(name)) {
                close()
                Guide.say(qsTr("Style saved"))
            } else {
                field.error = qsTr("It was not possible to save the style")
            }
        }

        TextField {
            id: field

            implicitWidth: saving.availableWidth
            label: qsTr("Name of the style")
            placeholder: qsTr("Name of the style")
            maximumLength: 24
            onEdited: error = ""
        }
    }
    AppDialog {
        id: removal

        property string name: ""

        title: qsTr("Delete the style %1?").arg(name)
        text: qsTr("The desktop stays as it is now.")
        confirmation: qsTr("Delete")
        danger: true
        onConfirmed: {
            Desktop.removeStyle(name)
            close()
        }
    }
}
