import QtQuick
import Orla

// A key of the calculator. Enter is the result wherever the keyboard is, and the space bar presses the key.
Button {
    id: root

    // One of Calculator.Key.
    required property int key
    // For assistive programs, where its text is not a word.
    property string description: text

    takesEnter: false
    leftPadding: 0
    rightPadding: 0
    Accessible.name: description
}
