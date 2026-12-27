#include "note_drafts.h"
#include "note_preferences.h"
#include "note_rescue.h"
#include "own_home.h"
#include "text_file.h"
#include "text_search.h"

#include <QSignalSpy>

#include <sys/stat.h>

#include <QProcess>

#include <sys/xattr.h>
#include <unistd.h>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
using Parts = QList<TextPart>;
} // namespace
Q_DECLARE_METATYPE(Orla::TextProblem)

// A text on its way from the disc and back, and what is looked for in it.
class NoteTextTest : public QObject
{
    Q_OBJECT

public:
    explicit NoteTextTest(const OwnHome &home) : m_home(home) {}

private Q_SLOTS:
    // Spec 0029, R2: whatever this application can change goes back byte by byte.
    void sameBytes_data()
    {
        QTest::addColumn<QByteArray>("bytes");
        QTest::addColumn<QString>("text");
        QTest::newRow("nothing") << QByteArray() << QString();
        QTest::newRow("accents") << QByteArray("Maré\nbaixa\n") << u"Maré\nbaixa\n"_s;
        QTest::newRow("no last line end") << QByteArray("um\ndois") << u"um\ndois"_s;
        QTest::newRow("many empty lines") << QByteArray("\n\n\n") << u"\n\n\n"_s;
        QTest::newRow("of Windows") << QByteArray("um\r\ndois\r\n") << u"um\ndois\n"_s;
        QTest::newRow("with a mark") << QByteArray("\xEF\xBB\xBFum\n") << u"um\n"_s;
        QTest::newRow("mark and Windows") << QByteArray("\xEF\xBB\xBFum\r\ndois") << u"um\ndois"_s;
        QTest::newRow("only a mark") << QByteArray("\xEF\xBB\xBF") << QString();
        QTest::newRow("other spaces") << QByteArray("a\xC2\xA0"
                                                    "b\tc\xE2\x80\x89"
                                                    "d")
                                      << u"a\u00a0b\tc\u2009d"_s;
        QTest::newRow("line separator") << QByteArray("a\xE2\x80\xA8"
                                                      "b")
                                        << u"a\u2028b"_s;
        QTest::newRow("beyond the first plane") << QByteArray("a\xF0\x9F\x8C\x8A"
                                                              "b")
                                                << u"a\U0001F30Ab"_s;
        QTest::newRow("apart accents") << QByteArray("a\xCC\x81") << u"a\u0301"_s;
    }
    void sameBytes()
    {
        QFETCH(QByteArray, bytes);
        const auto file = textFromBytes(bytes);
        QVERIFY(file);
        QTEST(file->text, "text");
        QVERIFY(!file->isForeign);
        QCOMPARE(bytesOf(*file), bytes);
    }

    // R5: these open, but nothing is written until the person allows it.
    void foreign_data()
    {
        QTest::addColumn<QByteArray>("bytes");
        QTest::addColumn<QString>("text");
        QTest::newRow("Windows 1252") << QByteArray("Mar\xE9 \x93"
                                                    "alta\x94")
                                      << u"Maré “alta”"_s;
        QTest::newRow("UTF-16") << QByteArray("\xFF\xFEM\0a\0r\0\xE9\0", 10) << u"Maré"_s;
        QTest::newRow("UTF-16, the other way") << QByteArray("\xFE\xFF\0M\0a\0r\0\xE9", 10) << u"Maré"_s;
        QTest::newRow("mixed line ends") << QByteArray("um\r\ndois\ntrês\r\n") << u"um\ndois\ntrês\n"_s;
        QTest::newRow("old Mac") << QByteArray("um\rdois") << u"um\ndois"_s;
        QTest::newRow("paragraph separator") << QByteArray("a\xE2\x80\xA9"
                                                           "b")
                                             << u"a\nb"_s;
        QTest::newRow("a cut letter") << QByteArray("ma\xC3") << u"maÃ"_s;
    }
    void foreign()
    {
        QFETCH(QByteArray, bytes);
        const auto file = textFromBytes(bytes);
        QVERIFY(file);
        QTEST(file->text, "text");
        QVERIFY(file->isForeign);
        // What it becomes opens as any other.
        const auto next = textFromBytes(bytesOf(*file));
        QVERIFY(next && !next->isForeign);
        QCOMPARE(next->text, file->text);
    }

    void refused_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<TextProblem>("problem");
        m_home.write(u"foto.txt"_s, QByteArray("\x89PNG\r\n\x1a\n\0\0\0\rIHDR", 16));
        m_home.write(u"velho.txt"_s, QByteArray("\xE9\x01\x02\x03"));
        m_home.write(u"grande.txt"_s, QByteArray(mostText + 1, 'x'));
        m_home.write(u"fechado.txt"_s);
        QDir().mkpath(m_home.path(u"pasta.txt"_s));
        QVERIFY(mkfifo(qPrintable(m_home.path(u"cano.txt"_s)), 0600) == 0);
        QFile::link(m_home.path(u"nada"_s), m_home.path(u"solto.txt"_s));
        QVERIFY(QFile::setPermissions(m_home.path(u"fechado.txt"_s), QFile::Permissions()));
        QTest::newRow("a picture") << u"foto.txt"_s << TextProblem::NotText;
        QTest::newRow("bytes of a program") << u"velho.txt"_s << TextProblem::NotText;
        QTest::newRow("too large") << u"grande.txt"_s << TextProblem::TooLarge;
        QTest::newRow("not for this person") << u"fechado.txt"_s << TextProblem::Forbidden;
        QTest::newRow("a folder") << u"pasta.txt"_s << TextProblem::NotAFile;
        // Reading it would wait for ever.
        QTest::newRow("a pipe") << u"cano.txt"_s << TextProblem::NotAFile;
        QTest::newRow("a loose link") << u"solto.txt"_s << TextProblem::Missing;
        QTest::newRow("nothing") << u"nada.txt"_s << TextProblem::Missing;
    }
    void refused()
    {
        QFETCH(QString, name);
        const auto file = readTextFile(m_home.path(name));
        QVERIFY(!file);
        QTEST(file.error(), "problem");
    }

    void mostFits()
    {
        m_home.write(u"cheio.txt"_s, QByteArray(mostText, 'x'));
        const auto file = readTextFile(m_home.path(u"cheio.txt"_s));
        QVERIFY(file);
        QCOMPARE(file->text.size(), mostText);
    }

    void writing()
    {
        m_home.write(u"nota.txt"_s, "antes");
        const QString path = m_home.path(u"nota.txt"_s);
        const auto permissions = QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ExeOwner;
        QVERIFY(QFile::setPermissions(path, permissions));
        auto file = readTextFile(path);
        QVERIFY(file && file->isWritable);
        QCOMPARE(file->stamp, FileStamp::of(path));
        file->text = u"depois"_s;
        const auto stamp = writeTextFile(path, *file);
        QVERIFY(stamp);
        QCOMPARE(*stamp, FileStamp::of(path));
        QCOMPARE(m_home.read(u"nota.txt"_s), "depois");
        // Qt repeats those of the owner as those of the user.
        QCOMPARE(QFile::permissions(path) & QFileDevice::Permissions(0x7077), permissions);
        // Nothing of the way there stays.
        QCOMPARE(m_home.names(u"."_s).filter(u"nota.txt"_s), QStringList(u"nota.txt"_s));
    }
    // What other programs noted about the file, and who may read it.
    void keepsWhatIsNoted()
    {
        m_home.write(u"nota.txt"_s, "antes");
        const QString path = m_home.path(u"nota.txt"_s);
        const QByteArray name = QFile::encodeName(path);
        QCOMPARE(setxattr(name.constData(), "user.xdg.tags", "casa", 4, 0), 0);
        QCOMPARE(QProcess::execute(u"setfacl"_s, {u"-m"_s, u"u:%1:r"_s.arg(getuid()), path}), 0);
        const auto lists = [&path] {
            QProcess process;
            process.start(u"getfacl"_s, {u"-cpn"_s, path});
            process.waitForFinished();
            return process.readAllStandardOutput();
        };
        const QByteArray before = lists();
        QVERIFY(before.contains("user:" + QByteArray::number(getuid()) + ":r--"));
        auto file = readTextFile(path);
        QVERIFY(file);
        file->text = u"depois"_s;
        QVERIFY(writeTextFile(path, *file));
        QCOMPARE(m_home.read(u"nota.txt"_s), "depois");
        QByteArray tags(16, '\0');
        QCOMPARE(getxattr(name.constData(), "user.xdg.tags", tags.data(), size_t(tags.size())), 4);
        QCOMPARE(tags.first(4), "casa");
        QCOMPARE(lists(), before);
    }
    // It would not open again.
    void tooMuch()
    {
        m_home.write(u"nota.txt"_s, "antes");
        const auto written = writeTextFile(m_home.path(u"nota.txt"_s), {.text = QString(mostText + 1, u'x')});
        QVERIFY(!written);
        QCOMPARE(written.error(), TextProblem::TooLarge);
        QCOMPARE(m_home.read(u"nota.txt"_s), "antes");
    }
    void signsOfTheEditor()
    {
        QCOMPARE(onlyText(u"a\uFFFCb"_s + QChar(0) + u"ç\t\n"_s), u"abç\t\n"_s);
    }
    void throughLink()
    {
        m_home.write(u"longe/real.txt"_s, "a");
        QVERIFY(QFile::link(m_home.path(u"longe/real.txt"_s), m_home.path(u"perto.txt"_s)));
        auto file = readTextFile(m_home.path(u"perto.txt"_s));
        QVERIFY(file);
        file->text = u"b"_s;
        QVERIFY(writeTextFile(m_home.path(u"perto.txt"_s), *file));
        QVERIFY(QFileInfo(m_home.path(u"perto.txt"_s)).isSymLink());
        QCOMPARE(m_home.read(u"longe/real.txt"_s), "b");
    }
    // The folder takes no new file, but the file can be changed.
    void closedFolder()
    {
        m_home.write(u"fixa/nota.txt"_s, "a");
        const QString folder = m_home.path(u"fixa"_s);
        QVERIFY(QFile::setPermissions(folder, QFile::ReadOwner | QFile::ExeOwner));
        const auto written = writeTextFile(m_home.path(u"fixa/nota.txt"_s), {.text = u"b"_s});
        QVERIFY(QFile::setPermissions(folder, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        QVERIFY(written);
        QCOMPARE(m_home.read(u"fixa/nota.txt"_s), "b");
    }
    void notWritten()
    {
        // The other disc of these tests has 3 MB.
        const QString path = u"/mnt/nota.txt"_s;
        QVERIFY(writeTextFile(path, {.text = u"antes"_s}));
        QFile rest(u"/mnt/resto"_s);
        QVERIFY(rest.open(QIODevice::WriteOnly));
        while (rest.write(QByteArray(65536, 'x')) == 65536 && rest.flush()) {
        }
        rest.close();
        const auto full = writeTextFile(path, {.text = QString(900'000, u'y')});
        rest.remove();
        QVERIFY(!full);
        QCOMPARE(full.error(), TextProblem::Full);
        QFile before(path);
        QVERIFY(before.open(QIODevice::ReadOnly));
        QCOMPARE(before.readAll(), "antes");
        QVERIFY(QFile::remove(path));

        m_home.write(u"alheia/nota.txt"_s);
        QVERIFY(QFile::setPermissions(m_home.path(u"alheia/nota.txt"_s), QFile::ReadOwner));
        QVERIFY(QFile::setPermissions(m_home.path(u"alheia"_s), QFile::ReadOwner | QFile::ExeOwner));
        const auto forbidden = writeTextFile(m_home.path(u"alheia/nota.txt"_s), {.text = u"b"_s});
        QVERIFY(
            QFile::setPermissions(m_home.path(u"alheia"_s), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        QVERIFY(!forbidden);
        QCOMPARE(forbidden.error(), TextProblem::Forbidden);
        QCOMPARE(writeTextFile(m_home.path(u"sem/pasta.txt"_s), {}).error_or(TextProblem::Full), TextProblem::Missing);
    }

    // R8: the parts are those of the text, whatever was looked for.
    void search_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("words");
        QTest::addColumn<QStringList>("found");
        QTest::newRow("none") << u"maré"_s << u"vento"_s << QStringList();
        QTest::newRow("nothing to look for") << u"maré"_s << QString() << QStringList();
        QTest::newRow("case and accents")
            << u"Maré, MARE, mare\u0301 e mar"_s << u"maré"_s << QStringList{u"Maré"_s, u"MARE"_s, u"mare\u0301"_s};
        QTest::newRow("accent of the text") << u"São"_s << u"sa"_s << QStringList{u"Sã"_s};
        QTest::newRow("one after the other") << u"aaaa"_s << u"aa"_s << QStringList{u"aa"_s, u"aa"_s};
        // A syllable of Korean, which is three letters when it is taken apart.
        QTest::newRow("half of a letter") << u"\uac01"_s << u"\uac00"_s << QStringList{u"\uac01"_s};
        QTest::newRow("after a long letter") << u"\U0001F30A maré"_s << u"mar"_s << QStringList{u"mar"_s};
        QTest::newRow("two lines") << u"um\ndois"_s << u"m\nd"_s << QStringList{u"m\nd"_s};
        QTest::newRow("other capital letters") << u"ΣΊΣΥΦΟΣ"_s << u"σισυ"_s << QStringList{u"ΣΊΣΥ"_s};
    }
    void search()
    {
        QFETCH(QString, text);
        QFETCH(QString, words);
        QStringList found;
        const Parts parts = FoldedText(text).find(words);
        for (const TextPart &part : parts) {
            found.append(text.sliced(part.from, part.length));
        }
        QTEST(found, "found");
        QCOMPARE(!parts.isEmpty() || words.isEmpty(), FoldedText(text).contains(words));
    }

    // R3 and R13.
    void drafts()
    {
        const QString folder = m_home.path(u"home/.local/state/orla/notes"_s);
        QCOMPARE(NoteDrafts::defaultFolder(), folder);
        const NoteDrafts drafts;
        const QString path = m_home.path(u"home/Documentos/nota.txt"_s);
        QVERIFY(!drafts.find(path));
        const QDateTime when(QDate(2026, 12, 24), QTime(9, 41));
        QVERIFY(drafts.keep({.path = path, .text = u"um\ndois ação"_s, .when = when}));
        QVERIFY(drafts.keep({.path = path, .text = u"um\ntrês"_s, .when = when}));
        const NoteDraft draft = drafts.find(path).value_or(NoteDraft{});
        QCOMPARE(draft.text, u"um\ntrês"_s);
        QCOMPARE(draft.when, when);
        // One file, only for this person, and its name tells nothing.
        const QStringList names = m_home.names(u"home/.local/state/orla/notes"_s);
        QCOMPARE(names.size(), 1);
        QVERIFY(!names.constFirst().contains(u"nota"_s));
        const QFileDevice::Permissions others(0x0077);
        QCOMPARE(QFile::permissions(folder) & others, QFileDevice::Permissions());
        QCOMPARE(QFile::permissions(folder + u'/' + names.constFirst()) & others, QFileDevice::Permissions());

        QCOMPARE(drafts.lost().size(), 1);
        m_home.write(u"home/Documentos/nota.txt"_s);
        QCOMPARE(drafts.lost().size(), 0);
        drafts.drop(path);
        QVERIFY(!drafts.find(path));
        QCOMPARE(m_home.names(u"home/.local/state/orla/notes"_s), QStringList());
    }
    // A person does not know that these are there: they come to the documents.
    void rescue()
    {
        const NoteDrafts drafts;
        const QDateTime now = QDateTime::currentDateTime();
        const QString documents = m_home.path(u"home/Documentos/"_s);
        m_home.write(u"home/Documentos/Lista.txt"_s, "outra");
        m_home.write(u"home/Área de trabalho/aberta.txt"_s, "um");
        const auto keep = [&](const QString &path, const QDateTime &when) {
            QVERIFY(drafts.keep({.path = m_home.path(path), .text = QFileInfo(path).fileName(), .when = when}));
        };
        keep(u"home/Área de trabalho/Lista.txt"_s, now);
        keep(u"home/Área de trabalho/aberta.txt"_s, now); // Its document asks about it.
        keep(u"home/Disco/fora.txt"_s, now.addDays(-2));  // That disc may come back.
        keep(u"home/Disco/antiga.txt"_s, now.addDays(-8));
        QStringList names = NoteRescue::rescue();
        names.sort();
        QCOMPARE(names, QStringList({u"Lista 2.txt"_s, u"antiga.txt"_s}));
        QCOMPARE(m_home.read(u"home/Documentos/Lista 2.txt"_s), "Lista.txt");
        QCOMPARE(m_home.read(u"home/Documentos/Lista.txt"_s), "outra");
        QCOMPARE(NoteRescue::rescue(), QStringList());
        QVERIFY(drafts.find(m_home.path(u"home/Disco/fora.txt"_s)));
        QVERIFY(drafts.find(m_home.path(u"home/Área de trabalho/aberta.txt"_s)));
        QVERIFY(!drafts.find(m_home.path(u"home/Disco/antiga.txt"_s)));
        QVERIFY(QDir(NoteDrafts::defaultFolder()).removeRecursively());
    }
    void damagedDrafts()
    {
        const NoteDrafts drafts;
        const QString path = m_home.path(u"home/Documentos/outra.txt"_s);
        QVERIFY(drafts.keep({.path = path, .text = u"a"_s, .when = QDateTime::currentDateTime()}));
        const QString name = u"home/.local/state/orla/notes/"_s + m_home.names(u"home/.local/state/orla/notes"_s).at(0);
        for (const QByteArray &damaged :
             {QByteArray(), QByteArray("{"), QByteArray("[]"), QByteArray(R"({"path": 3})"),
              QByteArray(R"({"path": "relativo", "text": "a"})"), QByteArray(R"({"path": "/outro", "text": "a"})")}) {
            m_home.write(name, damaged);
            QVERIFY2(!drafts.find(path), damaged.constData());
        }
        drafts.drop(path);
        // Without a place for them, nothing is said to be safe.
        m_home.write(u"arquivo"_s);
        QVERIFY(!NoteDrafts(m_home.path(u"arquivo/dentro"_s)).keep({.path = path, .text = u"a"_s, .when = {}}));
    }

    // R10.
    void preferences()
    {
        m_home.write(u"home/.config/orlarc"_s, "[Notes]\nSize=99\nFixedWidth=talvez\nWraps=false\n");
        const auto config = KSharedConfig::openConfig(u"orlarc"_s);
        NotePreferences preferences(config);
        QCOMPARE(preferences.size(), 16);
        QCOMPARE(preferences.hasFixedWidth(), false);
        QCOMPARE(preferences.wraps(), false);
        const QSignalSpy changed(&preferences, &NotePreferences::changed);
        preferences.setSize(40);
        QCOMPARE(preferences.size(), 30);
        preferences.setSize(1);
        QCOMPARE(preferences.size(), 12);
        preferences.setSize(12);
        QCOMPARE(changed.count(), 2);
        preferences.setFixedWidth(true);
        QVERIFY(m_home.read(u"home/.config/orlarc"_s).contains("FixedWidth=true"));
        QVERIFY(m_home.read(u"home/.config/orlarc"_s).contains("Size=12"));
    }

private:
    const OwnHome &m_home;
};

int main(int argc, char **argv)
{
    const OwnHome home;
    const QCoreApplication application(argc, argv);
    NoteTextTest test(home);
    return QTest::qExec(&test, argc, argv);
}

#include "tst_note_text.moc"
