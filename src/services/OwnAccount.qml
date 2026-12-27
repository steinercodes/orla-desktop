pragma Singleton
import QtQml
import Orla.Settings

// The person of this session, as every part of Orla shows them. The picture is the one that was chosen in Orla, and until
// then the one that the account has in the system.
QtObject {
    readonly property var symbols: ["fWave", "fSail", "fLight", "fLeaf", "fShell", "fFish"]
    // All that a person can choose.
    readonly property var choices: ["letter", ...symbols, ...Wallpapers.ids]
    readonly property var titles: ({
        letter: qsTr("Letter of the name"), fWave: qsTr("Wave"), fSail: qsTr("Sail"), fLight: qsTr("Lighthouse"),
        fLeaf: qsTr("Leaf"), fShell: qsTr("Shell"), fFish: qsTr("Fish")
    })
    readonly property string name: Accounts.own.name
    readonly property string face: AccountPreferences.face
    readonly property string accent: AccountPreferences.color
    readonly property string symbol: symbolOf(face)
    readonly property url picture: face === "" ? Accounts.own.picture : pictureOf(face)

    function titleOf(face) {
        return titles[face] ?? qsTr("Picture %1").arg(Wallpapers.names[face])
    }
    function symbolOf(face) {
        return symbols.includes(face) ? face : ""
    }
    function pictureOf(face) {
        return Wallpapers.ids.includes(face) ? Wallpapers.picture(face, false) : ""
    }
}
