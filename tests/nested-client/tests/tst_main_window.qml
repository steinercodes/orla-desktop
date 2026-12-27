import QtQuick
import QtTest
import Orla.NestedClient

TestCase {
    id: testCase

    property Main window: null

    name: "MainWindow"
    when: windowShown

    Component {
        id: windowComponent

        Main {
            socketName: "orla-dev-test"
        }
    }

    function init() {
        window = createTemporaryObject(windowComponent, testCase);
        verify(window);
        window.requestActivate();
        tryCompare(window, "active", true);
        // Item focus is delivered one event loop pass after the first window activates.
        tryCompare(item("input"), "activeFocus", true);
    }

    function item(name) {
        const found = findChild(window, name);
        verify(found, name);
        return found;
    }

    function test_showsSession() {
        verify(item("sessionText").text.includes("orla-dev-test"));
        verify(item("sessionText").text.includes(Qt.platform.pluginName));
    }

    function test_typingUpdatesEcho() {
        keyClick(Qt.Key_O);
        keyClick(Qt.Key_K);
        compare(item("input").text, "ok");
        verify(item("echoText").text.endsWith("ok"));
    }

    function test_pointerActivatesButton() {
        mouseClick(item("button"));
        compare(window.activationCount, 1);
    }

    function test_keyboardReachesAndActivatesButton_data() {
        return [
            { tag: "return", key: Qt.Key_Return },
            { tag: "enter", key: Qt.Key_Enter },
            { tag: "space", key: Qt.Key_Space }
        ];
    }

    function test_keyboardReachesAndActivatesButton(data) {
        keyClick(Qt.Key_Tab);
        verify(item("button").activeFocus);
        keyClick(data.key);
        compare(window.activationCount, 1);
    }

    function test_resizeUpdatesReportedSize() {
        window.width = 800;
        window.height = 500;
        tryVerify(() => item("sizeText").text.includes("800 × 500"));
        tryCompare(item("input"), "width", 800 - 2 * 32);
    }
}
