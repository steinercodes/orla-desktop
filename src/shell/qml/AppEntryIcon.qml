import QtQuick
import Orla
import Orla.Shell

ApplicationIcon {
    required property appEntry entry

    name: entry.ownIcon ? "" : entry.icon
    ownName: entry.ownIcon ? entry.icon : ""
}
