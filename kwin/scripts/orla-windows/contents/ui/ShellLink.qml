import QtQuick
import org.kde.kwin as Compositor

// The way to the shell and back: WindowPlaces of src/shell. The script tells what happens by calling it. For the other
// way, it asks for orders with a call that the shell only answers when it has one.
Item {
    id: root

    // Whether windows of the shell are there. Without them nobody answers.
    required property bool shellIsOpen

    signal ordered(order: var)

    property bool listening: false
    // The first call tells the shell that this side knows nothing yet.
    property bool fresh: true

    function tell(news) {
        report.arguments = [JSON.stringify(news)]
        report.call()
    }
    function listen() {
        if (shellIsOpen && !listening) {
            listening = true
            wait.arguments = [fresh]
            wait.call()
        }
    }

    onShellIsOpenChanged: listen()

    Compositor.DBusCall {
        id: report

        service: "org.orla.Shell"
        path: "/org/orla/Windows"
        dbusInterface: "org.orla.Windows"
        method: "Report"
    }
    Compositor.DBusCall {
        id: wait

        service: report.service
        path: report.path
        dbusInterface: report.dbusInterface
        method: "Wait"
        onFinished: values => {
            root.listening = false
            root.fresh = false
            // Before the orders, so that an error in one of them does not end the conversation.
            root.listen()
            JSON.parse(values[0]).forEach(order => root.ordered(order))
        }
        // The shell closed, or did not answer in time.
        onFailed: {
            root.listening = false
            root.fresh = true
            again.start()
        }
    }
    Timer {
        id: again

        interval: 1000
        onTriggered: root.listen()
    }
}
