import Orla.Services

// After a change of a monitor. Without an answer it goes back, because the person may not see anything.
Question {
    id: root

    property int seconds: DisplayKeeper.seconds
    // The seconds that pass do not begin another question.
    onAsksChanged: renewed()

    asks: DisplayKeeper.waiting
    title: qsTr("Keep the screen like this?")
    text: qsTr("It goes back to what it was in %n second(s).", "", seconds)
    confirmation: qsTr("Keep")
    refusal: qsTr("Go back")
    onAccepted: DisplayKeeper.keep()
    onRefused: DisplayKeeper.undo()
}
