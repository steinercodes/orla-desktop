#include "folder_model.h"
#include "icon_places.h"
#include "own_home.h"

#include <KConfigGroup>

#include <QGuiApplication>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
constexpr QSize cell(100, 106);
} // namespace

// Where the icons of the desktop go, with real files in a home of the test.
class IconPlacesTest : public QObject
{
    Q_OBJECT

public:
    explicit IconPlacesTest(const OwnHome &home) : m_home(home) {}

private Q_SLOTS:
    void init()
    {
        QDir(m_home.path(u"home/mesa"_s)).removeRecursively();
        QDir().mkpath(m_home.path(u"home/mesa"_s));
        QFile::remove(m_home.path(u"home/places"_s));
        m_store = KSharedConfig::openConfig(m_home.path(u"home/places"_s), KConfig::SimpleConfig);
        m_store->reparseConfiguration();
    }

    void firstFreeOnes()
    {
        write({u"c"_s, u"a"_s, u"d"_s, u"b"_s});
        const auto desktop = open();
        QCOMPARE(desktop->cells(), (Cells{{u"a"_s, {0, 0}}, {u"b"_s, {0, 1}}, {u"c"_s, {0, 2}}, {u"d"_s, {1, 0}}}));
        QCOMPARE(desktop->places.left(), 0);
        QVERIFY(desktop->places.rest().isEmpty());
        // 4 pixels of the cell are between two of them, and a short name has only one line.
        QCOMPARE(desktop->places.place(3), QRectF(100, 0, 96, 85));
        QVERIFY(desktop->places.place(4).isEmpty());
        QVERIFY(desktop->places.place(-1).isEmpty());
        QCOMPARE(desktop->places.rowsIn({110, 10, 1, 1}), QList{3});
        QVERIFY(desktop->places.rowsIn({110, 90, 1, 1}).isEmpty());
    }

    void longNames()
    {
        write({u"a"_s, u"Um nome que precisa de mais de uma linha.txt"_s});
        const auto desktop = open();
        QCOMPARE(desktop->places.place(0).height(), 85);
        QCOMPARE(desktop->places.place(1).height(), 101);
    }

    void moved()
    {
        write({u"a"_s, u"b"_s, u"c"_s, u"d"_s});
        {
            const auto desktop = open();
            // To the nearest cell. The others stay where they are, also those behind it.
            desktop->places.moveBy({url(u"a"_s)}, {260, 90});
            QCOMPARE(desktop->cells(), (Cells{{u"a"_s, {3, 1}}, {u"b"_s, {0, 1}}, {u"c"_s, {0, 2}}, {u"d"_s, {1, 0}}}));
            // That one is taken: beside it.
            desktop->places.moveBy({url(u"d"_s)}, {200, 106});
            QCOMPARE(desktop->cells().value(u"d"_s), QPointF(2, 1));
            // Never out of the screen.
            desktop->places.moveBy({url(u"b"_s), url(u"c"_s)}, {-5000, 5000});
            QCOMPARE(desktop->cells().value(u"b"_s), QPointF(0, 2));
            QCOMPARE(desktop->cells().value(u"c"_s), QPointF(0, 1));
        }
        // And it is like that the next time.
        const auto desktop = open();
        QCOMPARE(desktop->cells(), (Cells{{u"a"_s, {3, 1}}, {u"b"_s, {0, 2}}, {u"c"_s, {0, 1}}, {u"d"_s, {2, 1}}}));
    }

    void together()
    {
        write({u"a"_s, u"b"_s, u"c"_s});
        const auto desktop = open();
        // Where one of them was is free for the others.
        desktop->places.moveBy({url(u"a"_s), url(u"b"_s)}, {0, 106});
        QCOMPARE(desktop->cells(), (Cells{{u"a"_s, {0, 1}}, {u"b"_s, {1, 2}}, {u"c"_s, {0, 2}}}));
    }

    void withoutTheGrid()
    {
        write({u"a"_s, u"b"_s});
        const auto desktop = open();
        desktop->places.setAligned(false);
        desktop->places.moveBy({url(u"a"_s)}, {150, 40});
        QCOMPARE(desktop->places.place(0).topLeft(), QPointF(150, 40));
        // Over the other one: the last one is on top, and gets the click.
        desktop->places.moveBy({url(u"b"_s)}, {160, -60});
        QCOMPARE(desktop->places.rowsIn({170, 60, 1, 1}), (QList{1, 0}));
        // With the grid again, nobody covers anybody.
        desktop->places.setAligned(true);
        QTRY_COMPARE(desktop->cells().value(u"a"_s), QPointF(2, 0));
        QVERIFY(desktop->cells().value(u"b"_s) != QPointF(2, 0));
    }

    void otherNames()
    {
        write({u"a"_s, u"b"_s, u"c"_s});
        const auto desktop = open();
        desktop->places.moveBy({url(u"b"_s)}, {300, 0});
        // Told by the program that does it, as KIO does.
        QVERIFY(QFile::rename(path(u"b"_s), path(u"z"_s)));
        Q_EMIT desktop->files.renamed(url(u"b"_s), url(u"z"_s));
        QTRY_COMPARE(desktop->cells(), (Cells{{u"a"_s, {0, 0}}, {u"c"_s, {0, 2}}, {u"z"_s, {3, 1}}}));
    }

    void anotherScreen()
    {
        write({u"a"_s, u"b"_s, u"c"_s});
        const auto desktop = open();
        desktop->places.moveBy({url(u"b"_s)}, {300, 106});
        QCOMPARE(desktop->cells().value(u"b"_s), QPointF(3, 2));
        desktop->places.setColumns(2);
        desktop->places.setRows(2);
        QTRY_COMPARE(desktop->cells(), (Cells{{u"a"_s, {0, 0}}, {u"b"_s, {1, 1}}, {u"c"_s, {0, 1}}}));
        // Something else is moved meanwhile.
        desktop->places.moveBy({url(u"a"_s)}, {100, 0});
        desktop->places.setColumns(4);
        desktop->places.setRows(3);
        QTRY_COMPARE(desktop->cells().value(u"b"_s), QPointF(3, 2));
        QCOMPARE(desktop->cells().value(u"a"_s), QPointF(1, 0));
        // Larger icons.
        desktop->places.setCell({118, 124});
        QTRY_COMPARE(desktop->places.place(desktop->files.rowOf(url(u"b"_s))).topLeft(), QPointF(354, 248));
    }

    void tooMany()
    {
        QStringList names;
        for (int i = 10; i < 30; ++i) {
            names.append(u"arquivo %1"_s.arg(i));
        }
        write(names);
        const auto desktop = open();
        // The last cell tells about the others.
        QCOMPARE(desktop->places.shown().size(), 11);
        QCOMPARE(desktop->places.left(), 9);
        QCOMPARE(desktop->places.rest(), QRectF(300, 212, 96, 101));
        QVERIFY(!desktop->cells().values().contains(QPointF(3, 2)));
        // Also when one of them is taken there.
        desktop->places.moveBy({url(names.first())}, {300, 212});
        QCOMPARE(desktop->places.shown().size(), 11);
        QVERIFY(!desktop->cells().values().contains(QPointF(3, 2)));
        // The next one takes the place of one that goes away.
        QVERIFY(QFile::remove(path(names.at(5))));
        QTRY_COMPARE(desktop->places.left(), 8);
        QCOMPARE(desktop->places.shown().size(), 11);
    }

    void arriving()
    {
        write({u"a"_s, u"b"_s});
        const auto desktop = open();
        desktop->places.expect({url(u"x"_s), url(u"y"_s)}, {250, 50});
        write({u"x"_s, u"y"_s});
        QTRY_COMPARE(desktop->files.count(), 4);
        QCOMPARE(desktop->cells().value(u"x"_s), QPointF(2, 0));
        QCOMPARE(desktop->cells().value(u"y"_s), QPointF(2, 1));
        // One that is known by another name only at the end.
        desktop->places.settle({url(u"x"_s), url(u"y (2)"_s)});
        write({u"y (2)"_s, u"z"_s});
        QTRY_COMPARE(desktop->files.count(), 6);
        QCOMPARE(desktop->cells().value(u"x"_s), QPointF(2, 0));
        QCOMPARE(desktop->cells().value(u"y (2)"_s), QPointF(2, 2));
        // Nobody waits for anything else.
        QCOMPARE(desktop->cells().value(u"z"_s), QPointF(0, 2));
        desktop->places.settle({url(u"z"_s)});
        QCOMPARE(desktop->cells().value(u"z"_s), QPointF(0, 2));
    }

    void othersStay()
    {
        write({u"b"_s, u"d"_s, u"e"_s});
        {
            const auto desktop = open();
            write({u"a"_s, u"c"_s});
            QTRY_COMPARE(desktop->files.count(), 5);
            QCOMPARE(desktop->cells(),
                     (Cells{{u"a"_s, {1, 0}}, {u"b"_s, {0, 0}}, {u"c"_s, {1, 1}}, {u"d"_s, {0, 1}}, {u"e"_s, {0, 2}}}));
            QVERIFY(QFile::remove(m_home.path(u"home/mesa/b"_s)));
            QTRY_COMPARE(desktop->files.count(), 4);
            QCOMPARE(desktop->cells(), (Cells{{u"a"_s, {1, 0}}, {u"c"_s, {1, 1}}, {u"d"_s, {0, 1}}, {u"e"_s, {0, 2}}}));
        }
        // Also in the next session.
        const auto desktop = open();
        QCOMPARE(desktop->cells(), (Cells{{u"a"_s, {1, 0}}, {u"c"_s, {1, 1}}, {u"d"_s, {0, 1}}, {u"e"_s, {0, 2}}}));
    }

    void arranged()
    {
        write({u"b10.txt"_s, u"b9.txt"_s, u"a.png"_s});
        QDir().mkpath(path(u"zebra"_s));
        const auto desktop = open();
        desktop->places.moveBy({url(u"a.png"_s)}, {300, 0});
        desktop->places.arrange(u"name"_s);
        QCOMPARE(desktop->cells(),
                 (Cells{{u"zebra"_s, {0, 0}}, {u"a.png"_s, {0, 1}}, {u"b9.txt"_s, {0, 2}}, {u"b10.txt"_s, {1, 0}}}));
        desktop->places.arrange(u"type"_s);
        QCOMPARE(desktop->cells().value(u"zebra"_s), QPointF(0, 0));
        // The two texts are together.
        QCOMPARE(std::abs(desktop->column(u"b9.txt"_s) - desktop->column(u"b10.txt"_s)), 1);
    }

    void steps()
    {
        write({u"a"_s, u"b"_s, u"c"_s, u"d"_s});
        const auto desktop = open();
        const auto step = [&](const QString &from, int key) {
            const int row = desktop->places.step(desktop->files.rowOf(url(from)), key, 0);
            return desktop->files.entry(row).name;
        };
        QCOMPARE(step(u"a"_s, Qt::Key_Down), u"b"_s);
        QCOMPARE(step(u"a"_s, Qt::Key_Right), u"d"_s);
        QCOMPARE(step(u"c"_s, Qt::Key_Right), u"d"_s); // The only one there.
        QCOMPARE(step(u"d"_s, Qt::Key_Left), u"a"_s);
        QCOMPARE(step(u"c"_s, Qt::Key_Down), u"c"_s); // Nothing there.
        QCOMPARE(step(u"b"_s, Qt::Key_Home), u"a"_s);
        QCOMPARE(step(u"b"_s, Qt::Key_End), u"d"_s);
        QCOMPARE(step(u"none"_s, Qt::Key_Down), u"a"_s);
    }

    void brokenStore()
    {
        const auto store = [this](const QString &name, const QString &value) {
            m_store->group(u"Places"_s).writeEntry(u'/' + name, value);
        };
        store(u"a"_s, u"3 1"_s);
        store(u"b"_s, u"far away"_s);
        store(u"c"_s, u"nan 1"_s);
        store(u"d"_s, u"1e300 -4"_s);
        store(u"e"_s, u"1e300 2"_s);
        write({u"a"_s, u"b"_s, u"c"_s, u"d"_s, u"e"_s});
        const auto desktop = open();
        QCOMPARE(desktop->cells(),
                 (Cells{{u"a"_s, {3, 1}}, {u"b"_s, {0, 0}}, {u"c"_s, {0, 1}}, {u"d"_s, {0, 2}}, {u"e"_s, {3, 2}}}));
    }

    void unusualNames()
    {
        const QStringList names{u"[a]"_s,      u"x=1"_s, u"acentuação ñ 你"_s, u"#c"_s,
                                u"nome[$e]"_s, u" b "_s, u"dois\npontos"_s};
        write(names);
        Cells before;
        {
            const auto desktop = open();
            desktop->places.moveBy({url(names.first())}, {300, 0});
            desktop->places.moveBy({url(names.at(4))}, {300, 0});
            before = desktop->cells();
        }
        m_store->reparseConfiguration();
        QCOMPARE(open()->cells(), before);
    }

    // The icons go to another monitor as soon as that is the primary one.
    void nextOneKnows()
    {
        write({u"a"_s, u"b"_s});
        const auto before = open();
        before->places.moveBy({url(u"b"_s)}, {300, 0});
        const auto after = open();
        QCOMPARE(after->cells(), before->cells());
        after->places.arrange(u"name"_s);
        QCOMPARE(open()->cells(), after->cells());
    }

    void forgets()
    {
        write({u"a"_s});
        for (int i = 0; i < 300; ++i) {
            m_store->group(u"Places"_s).writeEntry(u"/antigo %1"_s.arg(i), u"1 1"_s);
        }
        {
            const auto desktop = open();
            desktop->places.moveBy({url(u"a"_s)}, {300, 0});
        }
        QCOMPARE(m_store->group(u"Places"_s).keyList(), QStringList{u"/a"_s});
    }

    void many()
    {
        for (int i = 0; i < 1000; ++i) {
            m_home.write(u"home/mesa/arquivo %1.txt"_s.arg(i));
        }
        const auto desktop = open();
        desktop->places.setColumns(18);
        desktop->places.setRows(9);
        QTRY_COMPARE(desktop->places.shown().size(), 161);
        QElapsedTimer time;
        time.start();
        desktop->places.moveBy(desktop->files.selected(), {100, 0});
        for (int i = 0; i < 100; ++i) {
            desktop->places.moveBy({url(u"arquivo %1.txt"_s.arg(i))}, {100, 0});
        }
        qInfo("100 moves among 1000 files: %lld ms", time.elapsed());
#ifndef __SANITIZE_ADDRESS__
        QVERIFY2(time.elapsed() < 500, qPrintable(QString::number(time.elapsed())));
#endif
    }

private:
    using Cells = QMap<QString, QPointF>;

    struct Desktop {
        explicit Desktop(const KSharedConfig::Ptr &store) : places(store) {}
        [[nodiscard]] Cells cells() const
        {
            Cells result;
            const QList<int> shown = places.shown();
            for (const int row : shown) {
                const QPointF point = places.place(row).topLeft();
                result.insert(files.entry(row).url.fileName(), {point.x() / cell.width(), point.y() / cell.height()});
            }
            return result;
        }
        // Counted from the first one, down.
        [[nodiscard]] int column(const QString &name) const
        {
            const QPointF place = cells().value(name);
            return static_cast<int>((place.x() * places.rows()) + place.y());
        }

        FolderModel files;
        IconPlaces places;
    };

    [[nodiscard]] QString path(const QString &name) const
    {
        return m_home.path(u"home/mesa/"_s + name);
    }
    [[nodiscard]] QUrl url(const QString &name) const
    {
        return QUrl::fromLocalFile(path(name));
    }
    void write(const QStringList &names) const
    {
        for (const QString &name : names) {
            m_home.write(u"home/mesa/"_s + name);
        }
    }
    [[nodiscard]] std::unique_ptr<Desktop> open() const
    {
        auto desktop = std::make_unique<Desktop>(m_store);
        desktop->places.setColumns(4);
        desktop->places.setRows(3);
        desktop->places.setCell(cell);
        QFont font;
        font.setPixelSize(12);
        desktop->places.setFont(font);
        desktop->files.setFolder(m_home.url(u"home/mesa"_s));
        desktop->places.setList(&desktop->files);
        const bool isRead = QTest::qWaitFor([&] { return !desktop->files.isLoading(); });
        if (!isRead) {
            qFatal("The folder was not read");
        }
        QCoreApplication::processEvents();
        return desktop;
    }

    const OwnHome &m_home;
    KSharedConfig::Ptr m_store;
};

int main(int argc, char **argv)
{
    const OwnHome home;
    const QGuiApplication application(argc, argv);
    IconPlacesTest test(home);
    return QTest::qExec(&test, argc, argv);
}

#include "tst_icon_places.moc"
