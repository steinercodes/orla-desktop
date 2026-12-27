pragma Singleton
import QtQml

// How the interface tells about the discs that a person puts in and takes out.
QtObject {
    function note(disc) {
        switch (disc.step) {
        case "opening":
            return qsTr("Opening…")
        case "ejecting":
            return qsTr("Saving what is missing. Do not take it out yet")
        }
        switch (disc.state) {
        case "unknown":
            return qsTr("Orla does not know its format")
        case "locked":
            return qsTr("Protected by a password")
        case "open":
            return disc.free >= 0 ? qsTr("%1 free of %2").arg(Storage.text(disc.free)).arg(Storage.text(disc.size)) : Storage.text(disc.size)
        default:
            return Storage.text(disc.size)
        }
    }
    function out(name) {
        return qsTr("You can take %1 out").arg(name)
    }
    function toRead(name) {
        return qsTr("%1 only opened to read. It may have been taken out too early").arg(name)
    }
    function failure(name, reason, programs) {
        switch (reason) {
        case "busy":
            return programs !== "" ? qsTr("%1 is in use by %2. Close it and try again").arg(name).arg(programs)
                : qsTr("%1 is in use. Close what uses it and try again").arg(name)
        case "refused":
            return qsTr("There is no permission to do that with %1").arg(name)
        case "unreadable":
            return qsTr("%1 could not be read").arg(name)
        default:
            return qsTr("Something went wrong with %1. Try again").arg(name)
        }
    }
}
