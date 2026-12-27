import QtQuick
import Orla
import Orla.App
import Orla.Settings

// Any color for the accent. Its light and dark tones are the ones that Theme makes of it, so that texts stay legible.
AppDialog {
    id: root

    readonly property color chosen: Qt.hsva(hue.value / 360, saturation.value / 100, brightness.value / 100, 1)

    function openWith(color) {
        take(color)
        showCode()
        open()
    }
    function take(color) {
        hue.value = Math.round(Math.max(0, color.hsvHue) * 360)
        saturation.value = Math.round(color.hsvSaturation * 100)
        brightness.value = Math.round(color.hsvValue * 100)
    }
    function showCode() {
        code.text = write(chosen)
        code.error = ""
    }
    function write(color) {
        return String(color).slice(0, 7)
    }

    title: qsTr("Accent color")
    text: qsTr("Orla makes it lighter or darker when a text would be hard to read.")
    confirmation: qsTr("Use")
    ready: code.error === ""
    onConfirmed: {
        Appearance.customAccent = /^#[0-9a-fA-F]{6}$/.test(code.text) ? code.text : chosen
        Appearance.accent = "custom"
        close()
    }

    component Channel: Column {
        id: channel

        property alias value: slider.value
        property alias to: slider.to
        required property string name

        signal moved()


        Label {
            text: channel.name
            size: Theme.f1
            color: Theme.ink2
        }
        Slider {
            id: slider

            width: parent.width
            label: channel.name
            stepSize: 1
            onMoved: channel.moved()
        }
    }

    Rectangle {
        implicitWidth: root.availableWidth
        implicitHeight: Theme.controlHeight
        radius: Theme.buttonRadius
        color: root.chosen
        Accessible.role: Accessible.Graphic
        Accessible.name: qsTr("The chosen color: %1").arg(code.text)
    }
    Channel {
        id: hue

        width: root.availableWidth
        name: qsTr("Hue")
        to: 360
        onMoved: root.showCode()
    }
    Channel {
        id: saturation

        width: root.availableWidth
        name: qsTr("Saturation")
        to: 100
        onMoved: root.showCode()
    }
    Channel {
        id: brightness

        width: root.availableWidth
        name: qsTr("Brightness")
        to: 100
        onMoved: root.showCode()
    }
    TextField {
        id: code

        implicitWidth: root.availableWidth
        label: qsTr("Code of the color")
        placeholder: String(Theme.accents.mare.light)
        maximumLength: 7
        onEdited: {
            const valid = /^#[0-9a-fA-F]{6}$/.test(text)
            error = valid ? "" : qsTr("Write it as #0b7480")
            if (valid) {
                root.take(Qt.color(text))
            }
        }
    }
}
