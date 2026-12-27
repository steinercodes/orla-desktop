pragma ComponentBehavior: Bound
import QtQuick
import Orla.Files

// With which application a file of the desktop is opened.
Question {
    id: root

    readonly property ApplicationCase offer: ApplicationCase {}
    readonly property Component choices: ApplicationChoice {
        subject: root.offer
        onPicked: root.accepted("")
    }

    signal picked()

    function ask(files) {
        offer.begin(files)
        asks = true
        renewed()
    }

    title: offer.title
    text: offer.text
    confirmation: offer.confirmation
    ready: offer.ready
    choice: offer.applications.length > 0 ? choices : null
    onAccepted: {
        asks = false
        picked()
    }
    onRefused: asks = false
}
