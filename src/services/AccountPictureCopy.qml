import QtQuick
import Orla.Services

// The system has a copy of the picture that the person chose in Orla, which the login screen shows. This makes a new one
// after each change, from the largest face on the window.
Item {
    id: root

    // An AccountFace.
    required property var picture

    function copyLater() {
        if (OwnAccount.face !== "") {
            settled.restart()
        }
    }

    visible: false

    Connections {
        target: AccountPreferences
        function onChanged() { root.copyLater() }
    }
    Connections {
        target: OwnAccount
        function onNameChanged() {
            if (OwnAccount.face === "letter") {
                root.copyLater()
            }
        }
    }
    Timer {
        id: settled

        interval: 300
        onTriggered: {
            if (!root.picture.complete) {
                restart()
                return
            }
            root.picture.grabToImage(result => {
                if (result.saveToFile(Accounts.pictureFile)) {
                    Accounts.setOwnPicture()
                }
            }, Qt.size(256, 256))
        }
    }
}
