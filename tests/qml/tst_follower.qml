import QtQuick
import QtTest
import Orla
import Orla.Settings

// Runs in a private bus with a disposable configuration directory.
TestCase {
    name: "AppearanceFollower"

    AppearanceFollower {}

    function test_themeFollowsEveryPreference_data() {
        return [
            { tag: "dark", token: "dark", value: true },
            { tag: "font", token: "fontId", value: "mono" },
            { tag: "accent", token: "accentId", value: "coral" },
            { tag: "customAccent", token: "customAccent", value: Qt.color("#123456") },
            { tag: "glass", token: "glassAmount", value: 30 },
            { tag: "textScale", token: "textScale", value: 135 },
            { tag: "windowRadius", token: "windowRadius", value: 0 },
            { tag: "motion", token: "motionRequested", value: false },
            { tag: "highContrast", token: "highContrast", value: true },
            { tag: "strongFocus", token: "strongFocus", value: true }
        ]
    }

    function test_themeFollowsEveryPreference(data) {
        compare(Theme[data.token], Appearance[data.tag])
        verify(Theme[data.token] !== data.value)
        Appearance[data.tag] = data.value
        compare(Theme[data.token], data.value)
    }

    function test_interfaceIsInPortuguese() {
        compare(Theme.accents.mare.name, "Maré")
        compare(Theme.accents.ceu.name, "Céu")
    }
}
