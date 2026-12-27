pragma Singleton
import QtQml
import Orla.Files

// What any part of the settings may ask of their window.
QtObject {
    // To a section, and to a row of it when it has a title, or to the page of one of its things.
    signal asked(section: string, title: string, thing: string)
    signal said(text: string)
    // For AskDialog of src/app.
    signal questioned(question: var)
    // For the window that chooses files. "run" gets the address of the one that the person chose.
    signal fileWanted(request: fileRequest, run: var)

    function go(section, title = "", thing = "") {
        asked(section, title, thing)
    }
    function ask(question) {
        questioned(question)
    }
    function pick(request: fileRequest, run: var) {
        fileWanted(request, run)
    }
    function say(text) {
        said(text)
    }
}
