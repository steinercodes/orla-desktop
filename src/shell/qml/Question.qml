import QtQuick

// Something that waits for an answer of the person. QuestionContent.qml shows it, and QuestionWindow.qml decides when.
QtObject {
    // Whether it waits now.
    property bool asks: false
    property string title: ""
    property string text: ""
    // What helps to decide: a list of { name, value }.
    property var facts: []
    // To compare with another device or to write in it.
    property string code: ""
    // Without it there is only the button that gives up.
    property string confirmation: ""
    property string refusal: qsTr("Cancel")
    property bool danger: false
    // Enter gives up at first, so that nobody accepts it without looking.
    property bool cautious: danger

    // What to do for the answer, when that is not on the screen.
    property string hint: ""
    // Something to write.
    property bool writes: false
    property string label: ""
    property bool secret: false
    property bool digits: false
    property int longest: 128
    // What is wrong with the last answer, or nothing.
    property string problem: ""
    // Somebody is at the answer, which takes a moment.
    property bool checking: false
    // Beside of the title, for what it is about, and what the person may choose before the answer. That one has the
    // width of the dialog.
    property Component picture: null
    property Component choice: null
    // Whether it can be answered now.
    property bool ready: true
    // Another way to answer it, with a button of its own.
    property string alternative: ""

    // What is wrong with this text before anybody else sees it, or nothing.
    function check(written) {
        return ""
    }

    // The next question, or the same again after a wrong answer.
    signal renewed()
    // The text is only for what the person writes.
    signal accepted(text: string)
    signal refused()
    signal diverted()
}
