import QtQuick
import Orla

// Where the columns of a list are, for its lines and for their titles: .fr of design/orla-kit.css, whose containers are
// as wide as the list with its margins.
Item {
    readonly property real container: width + 2 * Theme.filesPadding
    readonly property bool showsAll: container > Theme.fileNarrowWidth
    readonly property bool showsKind: container > Theme.fileNarrowestWidth
    readonly property int kindWidth: showsAll ? Theme.fileKindWidth : Theme.fileNarrowKindWidth
    readonly property real sizeStart: width - Theme.fileRowPadding - Theme.fileSizeWidth
    readonly property real dateStart: sizeStart - Theme.fileRowGap - Theme.fileDateWidth
    readonly property real kindStart: (showsAll ? dateStart - Theme.fileRowGap : width - Theme.fileRowPadding) - kindWidth
    readonly property real nameEnd: showsKind ? kindStart - Theme.fileRowGap : width - Theme.fileRowPadding
}
