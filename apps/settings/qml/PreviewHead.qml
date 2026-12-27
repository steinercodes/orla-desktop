import QtQuick
import Orla

// How the desktop is with what the page changes.
Item {
    implicitHeight: Math.floor(Theme.previewTopGap + picture.height + Theme.previewBottomGap)

    Miniature {
        id: picture

        x: Math.round((parent.width - width) / 2)
        y: Theme.previewTopGap
        width: Math.min(Theme.previewWidth, parent.width)
    }
}
