#include <QFile>
#include <QJSEngine>
#include <QLoggingCategory>
#include <QRegularExpression>
#include <QTest>

using namespace Qt::StringLiterals;

namespace
{
QString readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}
} // namespace

// The rules that the script of KWin uses, against the code of the prototype itself: both run here, side by side.
class PlacesTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        // Just what design/orla-janelas.js needs from the page and from orla-core.js.
        run(uR"(
            var window = { Orla: { S: { pins: [] }, APPS: {}, desks: [], uid: () => 'desk', emit() {}, save() {}, on() {},
                                     motion: () => false, clamp: (value, low, high) => Math.max(low, Math.min(high, value)) } };
            var document = { querySelector: () => null, addEventListener() {} };
            var setTimeout = () => 0, clearTimeout = () => {};
            var O = window.Orla;
        )"_s);
        // The prototype uses some of its functions above the line that declares them.
        QLoggingCategory::setFilterRules(u"qt.qml.usedbeforedeclared=false"_s);
        run(readFile(QStringLiteral(ORLA_DESIGN_DIR "/orla-janelas.js")));

        // The line of dragWin() that chooses the place.
        const QString page = readFile(QStringLiteral(ORLA_DESIGN_DIR "/Main.dc.html"));
        const QRegularExpressionMatch line =
            QRegularExpression(u"const X = ev\\.clientX, Y = ev\\.clientY, E = X < 14.*?;"_s).match(page);
        QVERIFY(line.hasMatch());
        run(u"function chosen(ev) { const wm = O.wm; %1 return z }"_s.arg(line.captured()));

        const QJSValue rules = m_engine.importModule(QStringLiteral(ORLA_SCRIPT_DIR "/rules.mjs"));
        QVERIFY2(!rules.isError(), qPrintable(rules.toString()));
        m_engine.globalObject().setProperty(u"rules"_s, rules);
        run(uR"(
            var names = { l: [0, 0, .5, 1], r: [.5, 0, .5, 1], tl: [0, 0, .5, .5], tr: [.5, 0, .5, .5], bl: [0, .5, .5, .5],
                            br: [.5, .5, .5, .5] };
            var flat = lists => [].concat(...lists);
            var rect = r => [r.x, r.y, r.w ?? r.width, r.h ?? r.height].join(' ');
            var place = p => p === null ? 'free' : typeof p === 'string' ? p : p.map(v => v.toFixed(6)).join(' ');
            var area = () => { const a = O.wm.area(); return { x: a.x, y: a.y, width: a.w, height: a.h } };
            function use(style, width, height) {
                Object.assign(O.S, O.STYLES.find(s => s.id === style).p);
                Object.assign(O.wm, { W: width, H: height, wins: [], z: 10, assist: null });
            }
            // As many windows as asked, opened in this order and with other heights than that.
            function fill(count) {
                O.wm.wins = Array.from({ length: count }, (_, i) => ({ id: 'w' + i, app: 'a' + i % 3, desk: O.wm.desk, x: 40 + i, y: 60 + i,
                    w: 500, h: 400, z: 100 + (i * 7) % 11, born: i, min: false, max: false, snap: null }));
                O.APPS = { a0: { w: 980, h: 640 }, a1: { w: 330, h: 510 }, a2: { w: 2000, h: 1500 } };
            }
            function same(actual, expected) {
                if (JSON.stringify(actual) !== JSON.stringify(expected)) {
                    throw new Error('\n  have ' + JSON.stringify(actual) + '\n  want ' + JSON.stringify(expected));
                }
            }
        )"_s);
    }

    void placesHaveTheAreaOfTheDesign_data()
    {
        everyScreen();
    }
    void placesHaveTheAreaOfTheDesign()
    {
        useScreen();
        run(uR"(
            for (const p of [...Object.values(names), ...flat(O.wm.LAYOUTS)]) {
                same(rect(rules.zone(area(), O.L().gap, p)), rect(O.wm.zone(p)));
            }
        )"_s);
    }

    void layoutsAreThoseOfTheDesign()
    {
        run(u"same(rules.layouts, O.wm.LAYOUTS)"_s);
    }

    void pointerChoosesTheSamePlace_data()
    {
        everyScreen();
    }
    void pointerChoosesTheSamePlace()
    {
        useScreen();
        // Around each limit, and well inside.
        run(uR"(
            O.S.edgeSnap = true;
            for (const x of [0, 13, 14, 15, 400, O.wm.W - 15, O.wm.W - 14, O.wm.W - 13, O.wm.W - 1]) {
                for (const y of [0, 11, 12, 129, 130, 131, 400, O.wm.H - 131, O.wm.H - 130, O.wm.H - 129, O.wm.H - 1]) {
                    const wanted = chosen({ clientX: x, clientY: y });
                    // The same on a monitor that is not the first one.
                    for (const screen of [[0, 0], [1920, 300]]) {
                        const found = rules.placeUnder({ x: x + screen[0], y: y + screen[1] },
                                                       { x: screen[0], y: screen[1], width: O.wm.W, height: O.wm.H });
                        same([x, y, found], [x, y, wanted === 'max' ? rules.maximized : wanted === null ? null : names[wanted]]);
                    }
                }
            }
        )"_s);
    }

    void gridIsThatOfTheDesign_data()
    {
        everyCount();
    }
    void gridIsThatOfTheDesign()
    {
        arrange(u"tile"_s, u"rules.grid(count)"_s, u"(a, b) => a.born - b.born"_s);
    }

    void columnsAreThoseOfTheDesign_data()
    {
        everyCount();
    }
    void columnsAreThoseOfTheDesign()
    {
        // From the one in front to the one behind. With a single window, the grid of the design decides.
        arrange(u"columns"_s, u"rules.columns(count)"_s, u"(a, b) => b.z - a.z"_s);
    }

    void cascadeIsThatOfTheDesign_data()
    {
        everyCount();
    }
    void cascadeIsThatOfTheDesign()
    {
        QFETCH(int, count);
        for (const auto &style : styles()) {
            for (const QSize size : screens()) {
                run(uR"((() => {
                    use('%1', %2, %3); fill(%4);
                    const order = [...O.wm.wins].sort((a, b) => a.z - b.z);
                    const sizes = order.map(w => ({ width: O.APPS[w.app].w, height: O.APPS[w.app].h }));
                    O.wm.cascade();
                    same(rules.cascade(area(), sizes).map(rect), order.map(w => rect(w)));
                })())"_s.arg(style)
                        .arg(size.width())
                        .arg(size.height())
                        .arg(count));
            }
        }
    }

    void theRestOfTheScreenIsOffered()
    {
        run(uR"(
            use('ilhas', 1440, 900);
            O.S.assist = true;
            const layouts = O.wm.LAYOUTS;
            const others = [[], ['r'], ['l'], ['tr'], ['bl', 'br'], ['tl', 'tr', 'bl', 'br']];
            const cases = [['l'], ['r'], ['tl'], ['br'], ...flat(layouts.map(l => l.map((p, i) => [p, l.filter((_, j) => j !== i)])))];
            for (const [wanted, rest] of cases) {
                for (const taken of others) {
                    fill(taken.length + 2);
                    taken.forEach((t, i) => { O.wm.wins[i + 1].snap = names[t].slice() });
                    O.wm.snap('w0', wanted, rest);
                    same(rules.spaceLeft(names[wanted] ?? wanted, rest ?? null, taken.map(t => names[t])), O.wm.assist?.zones ?? []);
                }
            }
        )"_s);
    }

    void dividerMovesTheNeighbors()
    {
        // Every edge between two windows, in each division of the screen and in a few grids, near and far.
        run(uR"(
            use('ilhas', 1440, 900);
            const divisions = [...O.wm.LAYOUTS, [[0, 0, .5, 1]], [[0, 0, .5, .5], [.5, .5, .5, .5]]];
            for (const count of [3, 5, 6, 9]) { fill(count); O.wm.tile(); divisions.push(O.wm.wins.map(w => w.snap)); }
            const sides = { w: 'left', e: 'right', n: 'top', s: 'bottom' };
            for (const division of divisions) {
                for (let moved = 0; moved < division.length; ++moved) {
                    fill(division.length);
                    O.wm.wins.forEach((w, i) => { w.snap = division[i].slice() });
                    same(rules.innerEdges(division[moved]), O.wm.edges(O.wm.wins[moved]).map(e => sides[e]));
                    for (const edge of O.wm.edges(O.wm.wins[moved])) {
                        for (const delta of [-.9, -.21, -.05, 0, .004, .13, .4, .9]) {
                            O.wm.wins.forEach((w, i) => { w.snap = division[i].slice() });
                            O.wm.split(O.wm.wins[moved], edge)(delta);
                            const places = division.map(p => p.slice());
                            same(rules.divide(places, moved, sides[edge], delta).map(place), O.wm.wins.map(w => place(w.snap)));
                            // What it is given stays the same, for the next step of the same drag.
                            same(places, division);
                        }
                    }
                }
            }
        )"_s);
    }

    // Beyond the design, where every window can be as small as its limit of a fifth of the screen.
    void dividerRespectsTheSmallestSizes()
    {
        run(uR"(
            const halves = [[0, 0, .5, 1], [.5, 0, .5, 1]];
            same(rules.divide(halves, 0, 'right', -.4).map(place), [[0, 0, .2, 1], [.2, 0, .8, 1]].map(place));
            same(rules.divide(halves, 0, 'right', -.4, [[.3, 0], [0, 0]]).map(place), [[0, 0, .3, 1], [.3, 0, .7, 1]].map(place));
            same(rules.divide(halves, 0, 'right', .4, [[0, 0], [.45, 0]]).map(place), [[0, 0, .55, 1], [.55, 0, .45, 1]].map(place));
            // There is no room for both: nothing moves.
            same(rules.divide(halves, 0, 'right', .1, [[.6, 0], [.6, 0]]).map(place), halves.map(place));
        )"_s);
    }

    void windowsThatDoNotFitStayOnTheScreen()
    {
        run(uR"(
            const work = { x: 8, y: 51, width: 1424, height: 763 };
            const right = rules.zone(work, 8, [.5, 0, .5, 1]);
            same(rect(rules.fit(right, { width: 300, height: 200 }, work)), rect(right));
            same(rect(rules.fit(right, { width: 900, height: 200 }, work)), rect({ x: 532, y: 51, width: 900, height: 763 }));
            same(rect(rules.fit(rules.zone(work, 8, [0, .5, .5, .5]), { width: 300, height: 500 }, work)),
                 rect({ x: 8, y: 314, width: 708, height: 500 }));
            // Larger than the screen: its title stays within reach.
            same(rect(rules.fit(right, { width: 1600, height: 900 }, work)), rect({ x: 8, y: 51, width: 1600, height: 900 }));
        )"_s);
    }

    void freeWindowsStayInsideTheNewArea()
    {
        // wm.refit(), when the style changes.
        run(uR"(
            use('leme', 1280, 800); fill(4);
            [[-50, -20, 500, 400], [1200, 700, 500, 400], [300, 200, 4000, 3000], [300, 200, 500, 400]].forEach((r, i) =>
                Object.assign(O.wm.wins[i], { x: r[0], y: r[1], w: r[2], h: r[3] }));
            const before = O.wm.wins.map(w => ({ x: w.x, y: w.y, width: w.w, height: w.h }));
            O.wm.refit();
            same(before.map(r => rect(rules.keepInside(r, area()))), O.wm.wins.map(rect));
        )"_s);
    }

private:
    static QStringList styles()
    {
        return {u"ilhas"_s, u"horizonte"_s, u"leme"_s, u"farol"_s, u"cais"_s, u"estibordo"_s};
    }
    static QList<QSize> screens()
    {
        return {{1440, 900}, {1280, 800}, {1920, 1080}, {2560, 1080}};
    }
    static void everyScreen()
    {
        QTest::addColumn<QString>("style");
        QTest::addColumn<QSize>("size");
        for (const QString &style : styles()) {
            for (const QSize size : screens()) {
                QTest::addRow("%s %dx%d", qPrintable(style), size.width(), size.height()) << style << size;
            }
        }
    }
    static void everyCount()
    {
        QTest::addColumn<int>("count");
        for (int count = 1; count <= 10; ++count) {
            QTest::addRow("%d", count) << count;
        }
    }

    void useScreen()
    {
        QFETCH(QString, style);
        QFETCH(QSize, size);
        run(u"use('%1', %2, %3)"_s.arg(style).arg(size.width()).arg(size.height()));
    }
    // "order" is how the prototype sorts the windows, to know which one has each place.
    void arrange(const QString &action, const QString &rule, const QString &order)
    {
        QFETCH(int, count);
        run(uR"((() => {
            use('ilhas', 1440, 900);
            const count = %4;
            fill(count);
            const order = [...O.wm.wins].sort(%3);
            O.wm.%1();
            same(%2.map(place), order.map(w => w.max ? 'maximized' : w.snap).filter(p => p !== null).map(place));
        })())"_s.arg(action, rule, order)
                .arg(count));
    }
    void run(const QString &code)
    {
        const QJSValue result = m_engine.evaluate(code);
        QVERIFY2(!result.isError(), qPrintable(result.toString() + u"\n"_s + result.property(u"stack"_s).toString()));
    }

    QJSEngine m_engine;
};

QTEST_GUILESS_MAIN(PlacesTest)
#include "tst_places.moc"
