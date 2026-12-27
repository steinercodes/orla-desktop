import Orla.App
import Orla.Files

// Asks with which application some files are opened.
AppDialog {
    id: root

    signal picked(subject: ApplicationCase)

    function ask(files) {
        offer.begin(files)
        open()
        choice.begin()
    }
    function pick() {
        close()
        picked(offer)
    }

    title: offer.title
    text: offer.text
    confirmation: offer.confirmation
    ready: offer.ready
    onConfirmed: pick()

    ApplicationCase { id: offer }
    ApplicationChoice {
        id: choice

        width: root.availableWidth
        subject: offer
        onPicked: root.pick()
    }
}
