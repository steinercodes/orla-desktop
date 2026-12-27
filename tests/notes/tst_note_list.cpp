#include "file_walk.h"
#include "note_list.h"
#include "own_home.h"

#include <QAbstractItemModelTester>
#include <QSignalSpy>

#include <ranges>

using namespace Orla;
using namespace Qt::StringLiterals;

// The documents of a person (spec 0029, R6).
class NoteListTest : public QObject
{
    Q_OBJECT

public:
    explicit NoteListTest(const OwnHome &home) : m_home(home) {}

private:
    // The last one that is written is the last one that changed.
    void write(const QString &name, const QByteArray &content = "x")
    {
        m_home.write(name, content);
        QFile file(m_home.path(name));
        QVERIFY(file.open(QIODevice::ReadWrite) &&
                file.setFileTime(QDateTime(QDate(2026, 12, 1), QTime(9, 0)).addSecs(m_moment++ * 60LL),
                                 QFileDevice::FileModificationTime));
    }
    [[nodiscard]] static QStringList titles(const NoteList &list)
    {
        QStringList titles;
        for (int row = 0; row < list.count(); ++row) {
            titles.append(list.entry(row).title);
        }
        return titles;
    }

private Q_SLOTS:
    void cleanup()
    {
        for (const QString &folder : {u"home/Documentos"_s, u"home/Área de trabalho"_s}) {
            QVERIFY(QDir(m_home.path(folder)).removeRecursively() && QDir().mkpath(m_home.path(folder)));
        }
    }

    void ofThePerson()
    {
        write(u"home/Documentos/Antiga.txt"_s, "Primeira linha\nSegunda\n");
        write(u"home/Documentos/Viagem/Praia/Longe/funda.md"_s, "# funda\n\nOnde ficar\n");
        write(u"home/Documentos/Viagem/Praia/Longe/Demais/oculta.txt"_s);
        write(u"home/Documentos/foto.jpg"_s);
        write(u"home/Documentos/.escondida.txt"_s);
        write(u"home/Documentos/projeto/.git/HEAD"_s);
        write(u"home/Documentos/projeto/README.md"_s);
        write(u"home/Documentos/projeto/docs/guia.md"_s);
        write(u"home/Imagens/legenda.txt"_s);
        write(u"home/Área de trabalho/Nova.TXT"_s, "Nova coisa\r\ne o resto");
        QFile::link(m_home.path(u"home/Imagens"_s), m_home.path(u"home/Documentos/atalho"_s));
        NoteList list;
        const QAbstractItemModelTester tester(list.rows());
        QVERIFY(!list.isReady());
        QTRY_VERIFY(list.isReady());
        QCOMPARE(titles(list), QStringList({u"Nova"_s, u"funda.md"_s, u"Antiga"_s}));
        QCOMPARE(list.entry(0).detail, u"e o resto"_s);
        QCOMPARE(list.entry(0).name, u"Nova.TXT"_s);
        QCOMPARE(list.entry(1).detail, u"Onde ficar"_s);
        QCOMPARE(list.entry(2).detail, u"Primeira linha"_s);
        QCOMPARE(list.rowOf(m_home.url(u"home/Documentos/Antiga.txt"_s)), 2);
        QCOMPARE(list.entry(9).title, QString());
        // The one that is open is there too, wherever it is and whatever its name.
        list.setCurrent(m_home.url(u"home/Imagens/legenda.txt"_s));
        QTRY_COMPARE(list.count(), 4);
        QCOMPARE(titles(list), QStringList({u"Nova"_s, u"legenda"_s, u"funda.md"_s, u"Antiga"_s}));
        list.setCurrent({});
        list.look();
        QTRY_COMPARE(list.count(), 3);
        QFile::remove(m_home.path(u"home/Imagens/legenda.txt"_s));
    }

    void details_data()
    {
        QTest::addColumn<QString>("title");
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("detail");
        QTest::newRow("nothing") << u"Nota"_s << QString() << QString();
        QTest::newRow("only spaces") << u"Nota"_s << u" \n\t\n"_s << QString();
        QTest::newRow("first line") << u"Nota"_s << u"\n  Café \nLeite"_s << u"Café"_s;
        QTest::newRow("after the title") << u"Compras"_s << u"Compras da semana\n\nCafé"_s << u"Café"_s;
        QTest::newRow("only the title") << u"Compras"_s << u"Compras\n"_s << u"Compras"_s;
        QTest::newRow("Markdown") << u"Compras.md"_s << u"## Compras\n### Café"_s << u"Café"_s;
        QTest::newRow("not Markdown") << u"Cores"_s << u"#fff"_s << u"#fff"_s;
    }
    void details()
    {
        QFETCH(QString, title);
        QFETCH(QString, text);
        QTEST(NoteList::detailOf(title, text), "detail");
    }

    void follows()
    {
        write(u"home/Documentos/a.txt"_s);
        NoteList list;
        const QAbstractItemModelTester tester(list.rows());
        QTRY_COMPARE(titles(list), QStringList(u"a"_s));
        write(u"home/Documentos/b.txt"_s);
        QTRY_COMPARE(titles(list), QStringList({u"b"_s, u"a"_s}));
        QDir().mkpath(m_home.path(u"home/Documentos/Nova"_s));
        QTRY_VERIFY(list.count() == 2);
        QTest::qWait(500);
        write(u"home/Documentos/Nova/c.txt"_s, "dentro");
        QTRY_COMPARE(titles(list), QStringList({u"c"_s, u"b"_s, u"a"_s}));
        QVERIFY(QFile::remove(m_home.path(u"home/Documentos/b.txt"_s)));
        QTRY_COMPARE(titles(list), QStringList({u"c"_s, u"a"_s}));
        QVERIFY(QFile::rename(m_home.path(u"home/Documentos/a.txt"_s), m_home.path(u"home/Documentos/z.txt"_s)));
        QTRY_COMPARE(titles(list), QStringList({u"c"_s, u"z"_s}));
    }

    void search()
    {
        write(u"home/Documentos/Compras.txt"_s, "Café em grãos");
        write(u"home/Documentos/Ideias.txt"_s, "Um papel de parede");
        write(u"home/Documentos/Cafeteira.md"_s, "manual");
        write(u"home/Documentos/dados.txt"_s, QByteArray("\0cafe", 5));
        NoteList list;
        QTRY_COMPARE(list.count(), 4);
        list.setWanted(u"CAFE"_s);
        QTRY_COMPARE(titles(list), QStringList({u"Cafeteira.md"_s, u"Compras"_s}));
        list.setWanted(u"nada disso"_s);
        QTRY_COMPARE(list.count(), 0);
        QVERIFY(list.isReady());
        list.setWanted(u"  "_s);
        QTRY_COMPARE(list.count(), 4);
    }

    void notTooMany()
    {
        for (int i = 0; i < NoteList::most + 20; ++i) {
            write(u"home/Documentos/%1.txt"_s.arg(i));
        }
        NoteList list;
        QTRY_VERIFY(list.isReady());
        QCOMPARE(list.count(), NoteList::most);
        QCOMPARE(list.entry(0).title, QString::number(NoteList::most + 19));
        // The search looks at all of them.
        list.setWanted(u"3.txt"_s);
        QTRY_VERIFY(titles(list).contains(u"3"_s));
    }

    // A window that closes while its list is being made.
    void leaves()
    {
        for (int i = 0; i < 50; ++i) {
            write(u"home/Documentos/%1.txt"_s.arg(i));
        }
        for (int i = 0; i < 20; ++i) {
            NoteList list;
            list.look();
            QTest::qWait(i % 4);
        }
    }

private:
    const OwnHome &m_home;
    int m_moment = 0;
};

int main(int argc, char **argv)
{
    const OwnHome home;
    const QGuiApplication application(argc, argv);
    NoteListTest test(home);
    return QTest::qExec(&test, argc, argv);
}

#include "tst_note_list.moc"
