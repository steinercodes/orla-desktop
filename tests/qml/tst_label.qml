import QtQuick
import QtTest
import Orla

TestCase {
    id: suite

    name: "Label"
    when: windowShown
    width: 600
    height: 400
    visible: true

    Component { id: labelType; Label {} }
    Component { id: metricsType; FontMetrics {} }

    function test_measuresMatchTheBrowser_data() {
        return textSamples.map((sample, index) => ({
            tag: `${sample.size} px, weight ${sample.weight || 400}, "${sample.text.slice(0, 12)}"${sample.width ? ", wrapped" : ""}`,
            sample: sample,
            expected: textMeasures[index]
        }))
    }

    // tests/visual/text.html lays out the same samples in Firefox with the prototype's own font files.
    function test_measuresMatchTheBrowser(data) {
        const sample = data.sample
        const label = createTemporaryObject(labelType, suite, {
            text: sample.text, size: sample.size, weight: sample.weight || 400,
            letterSpacing: sample.letterSpacing || 0, tabularDigits: !!sample.tabular, fixedWidth: !!sample.fixedWidth
        })
        if (sample.width) {
            label.wrapMode = Text.Wrap
            label.width = sample.width
            compare(label.lineCount, data.expected.lines)
            fuzzyCompare(label.implicitHeight, data.expected.height, 1)
        } else {
            fuzzyCompare(label.implicitWidth, data.expected.width, .5)
        }
    }

    function test_sizeIsNotRounded() {
        const label = createTemporaryObject(labelType, suite, { text: "Configurações", size: 13.5 })
        const rounded = createTemporaryObject(labelType, suite, { text: "Configurações", size: 14 })
        fuzzyCompare(label.implicitWidth / rounded.implicitWidth, 13.5 / 14, .001)
    }

    function test_cutsLongText() {
        const label = createTemporaryObject(labelType, suite, { text: "Documentos compartilhados", elide: Text.ElideRight })
        verify(!label.truncated)
        label.width = label.implicitWidth - 1
        verify(label.truncated)
        compare(reader.read(label).name, "Documentos compartilhados")
    }

    function test_heightFollowsTheLines() {
        const label = createTemporaryObject(labelType, suite, { text: "um\ndois\ntrês", size: 20, leading: 1.5 })
        compare(label.lineCount, 3)
        compare(label.implicitHeight, 90)
    }

    function test_digitsKeepTheirWidth() {
        const width = text => createTemporaryObject(labelType, suite, { text: text, tabularDigits: true, size: 26 }).implicitWidth
        fuzzyCompare(width("11:11"), width("08:48"), .01)
    }

    function test_plainTextOnly() {
        const label = createTemporaryObject(labelType, suite, { text: "<b>a</b>" })
        const other = createTemporaryObject(labelType, suite, { text: "a" })
        verify(label.implicitWidth > 3 * other.implicitWidth)
        compare(reader.read(label).name, "<b>a</b>")
    }

    function test_emptyTextTakesNoWidth() {
        const label = createTemporaryObject(labelType, suite, {})
        compare(label.implicitWidth, 0)
        verify(label.implicitHeight > 0)
    }

    function test_readableByAssistivePrograms() {
        const label = createTemporaryObject(labelType, suite, { text: "Rede" })
        compare(reader.read(label).role, "StaticText")
        compare(reader.read(label).name, "Rede")
    }
}
