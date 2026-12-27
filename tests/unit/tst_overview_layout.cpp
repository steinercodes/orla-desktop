#include "overview_layout.h"

#include <QFile>
#include <QJSEngine>
#include <QJSValueIterator>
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

// Spec 0015, R1: where everything is in the overview, against ovGeo() and cells() of the prototype itself.
class OverviewLayoutTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        run(uR"(
            var window = { Orla: { S: { pins: [] }, APPS: {}, desks: [], uid: () => 'desk', emit() {}, save() {}, on() {},
                                     motion: () => false, clamp: (value, low, high) => Math.max(low, Math.min(high, value)) } };
            var document = { querySelector: () => null, addEventListener() {} };
            var setTimeout = () => 0, clearTimeout = () => {};
            var O = window.Orla;
        )"_s);
        QLoggingCategory::setFilterRules(u"qt.qml.usedbeforedeclared=false"_s);
        run(readFile(QStringLiteral(ORLA_DESIGN_DIR "/orla-janelas.js")));
        const QString page = readFile(QStringLiteral(ORLA_DESIGN_DIR "/Main.dc.html"));
        const QRegularExpressionMatch code =
            QRegularExpression(u"^  ovGeo\\(\\) \\{.*?^  \\}$"_s,
                               QRegularExpression::MultilineOption | QRegularExpression::DotMatchesEverythingOption)
                .match(page);
        QVERIFY(code.hasMatch());
        QString methods = code.captured();
        methods.replace(u"\n  cells()"_s, u",\n  cells()"_s);
        run(u"var page = {%1};"_s.arg(methods));
        // Windows of many sizes, opened in this order and with other heights than that.
        run(uR"(
            function open(style, width, height, sizes) {
                Object.assign(O.S, O.STYLES.find(s => s.id === style).p);
                Object.assign(O.wm, { W: width, H: height, z: 10, overview: true, wins: sizes.map((size, i) => ({ id: 'w' + i, app: 'a',
                    desk: O.wm.desk, x: 40 * i, y: 30 * i, w: size[0], h: size[1], z: 100 + (i * 7) % 11, born: i, min: false,
                    max: false, snap: null })) });
                const cells = page.cells();
                return { insets: O.L().ins, measures: page.ovGeo(), cells: O.wm.wins.map(w => cells[w.id]) };
            }
        )"_s);
    }

    void isThatOfTheDesign_data()
    {
        QTest::addColumn<QString>("style");
        QTest::addColumn<QSize>("screen");
        QTest::addColumn<int>("count");
        for (const auto &style : {u"ilhas"_s, u"horizonte"_s, u"leme"_s, u"farol"_s, u"cais"_s, u"estibordo"_s}) {
            for (const QSize screen : {QSize(1440, 900), QSize(1280, 800), QSize(2560, 1080), QSize(1080, 1920)}) {
                for (const int count : {0, 1, 2, 3, 6, 10, 23}) {
                    QTest::addRow("%s %dx%d, %d", qPrintable(style), screen.width(), screen.height(), count)
                        << style << screen << count;
                }
            }
        }
    }
    void isThatOfTheDesign()
    {
        QFETCH(const QString, style);
        QFETCH(const QSize, screen);
        QFETCH(const int, count);
        const QList<QSize> kinds{{980, 640}, {330, 510}, {760, 560}, {1424, 763}, {520, 300}};
        QList<QSize> sizes;
        QStringList written;
        for (qsizetype i = 0; i < count; ++i) {
            sizes.append(kinds.at(i * i % kinds.size()));
            written.append(u"[%1, %2]"_s.arg(sizes.last().width()).arg(sizes.last().height()));
        }
        const QJSValue wanted = run(
            u"open('%1', %2, %3, [%4])"_s.arg(style).arg(screen.width()).arg(screen.height()).arg(written.join(u',')));
        const auto inset = [&wanted](const QString &side) {
            return wanted.property(u"insets"_s).property(side).toInt();
        };
        const Orla::OverviewMeasures measures =
            Orla::overviewMeasures({inset(u"l"_s), inset(u"t"_s), inset(u"r"_s), inset(u"b"_s)}, screen);
        const auto measure = [&wanted](const QString &name) {
            return wanted.property(u"measures"_s).property(name).toInt();
        };
        QCOMPARE(measures.room, QRect(measure(u"x"_s), measure(u"y"_s), measure(u"w"_s), measure(u"h"_s)));
        QCOMPARE(measures.miniature, QSize(measure(u"tw"_s), measure(u"th"_s)));
        QCOMPARE(measures.top, measure(u"top"_s));

        const QList<Orla::SmallWindow> windows = Orla::smallWindows(measures, sizes);
        QCOMPARE(windows.size(), count);
        for (int i = 0; i < count; ++i) {
            const QJSValue cell = wanted.property(u"cells"_s).property(static_cast<quint32>(i));
            QCOMPARE_LT(qAbs(windows[i].scale - cell.property(u"s"_s).toNumber()), 1e-6);
            QCOMPARE_LT(qAbs(windows[i].center.x() - cell.property(u"cx"_s).toNumber()), .001);
            QCOMPARE_LT(qAbs(windows[i].center.y() - cell.property(u"cy"_s).toNumber()), .001);
        }
    }

    // Beyond the design: a window that has no size yet, and a monitor without room for anything.
    void hasNoImpossiblePlace()
    {
        for (const QSize screen : {QSize(1440, 900), QSize(200, 100), QSize()}) {
            const QList<Orla::SmallWindow> windows =
                Orla::smallWindows(Orla::overviewMeasures({0, 43, 0, 74}, screen), {{}, {4000, 3000}, {1, 1}});
            QCOMPARE(windows.size(), 3);
            for (const Orla::SmallWindow &window : windows) {
                QVERIFY(qIsFinite(window.center.x()) && qIsFinite(window.center.y()));
                QVERIFY(window.scale >= .05 && window.scale <= 1);
            }
        }
    }

private:
    QJSValue run(const QString &code)
    {
        const QJSValue result = m_engine.evaluate(code);
        if (result.isError()) {
            QTest::qFail(qPrintable(result.toString()), __FILE__, __LINE__);
        }
        return result;
    }

    QJSEngine m_engine;
};

QTEST_GUILESS_MAIN(OverviewLayoutTest)
#include "tst_overview_layout.moc"
