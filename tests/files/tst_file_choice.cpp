#include "file_choice.h"
#include "folder_model.h"
#include "own_home.h"

#include <QElapsedTimer>
#include <QSignalSpy>

using namespace Orla;
using namespace Qt::StringLiterals;

// Spec 0027: what a person can answer to a program that wants files.
class FileChoiceTest : public QObject
{
    Q_OBJECT

public:
    explicit FileChoiceTest(const OwnHome &home) : m_home(home) {}

private Q_SLOTS:
    void init()
    {
        QDir(m_home.path(u"home/mesa"_s)).removeRecursively();
        m_home.write(u"home/mesa/a.png"_s);
        m_home.write(u"home/mesa/b.txt"_s);
        QDir().mkpath(m_home.path(u"home/mesa/Pasta"_s));
    }

    void filters_data()
    {
        QTest::addColumn<QStringList>("patterns");
        QTest::addColumn<QStringList>("types");
        QTest::addColumn<QStringList>("taken");
        const QStringList all{u"a.png"_s, u"B.PNG"_s, u"c.jpg"_s, u"d.txt"_s, u"e.tar.gz"_s, u"nada"_s};
        QTest::newRow("nothing") << QStringList() << QStringList() << all;
        QTest::newRow("name") << QStringList{u"*.png"_s} << QStringList() << QStringList{u"a.png"_s, u"B.PNG"_s};
        QTest::newRow("as GTK writes it")
            << QStringList{u"*.[pP][nN][gG]"_s} << QStringList() << QStringList{u"a.png"_s, u"B.PNG"_s};
        QTest::newRow("everything") << QStringList{u"*"_s} << QStringList() << all;
        QTest::newRow("type") << QStringList() << QStringList{u"image/png"_s} << QStringList{u"a.png"_s, u"B.PNG"_s};
        QTest::newRow("family") << QStringList() << QStringList{u"image/*"_s}
                                << QStringList{u"a.png"_s, u"B.PNG"_s, u"c.jpg"_s};
        QTest::newRow("every type") << QStringList() << QStringList{u"*/*"_s} << all;
        QTest::newRow("both") << QStringList{u"*.tar.gz"_s} << QStringList{u"text/plain"_s}
                              << QStringList{u"d.txt"_s, u"e.tar.gz"_s};
        QTest::newRow("one letter") << QStringList{u"?.TXT"_s, u"[!a-z]*"_s, u"[bx].*"_s} << QStringList()
                                    << QStringList{u"B.PNG"_s, u"d.txt"_s};
        QTest::newRow("two stars") << QStringList{u"*a*.g*"_s} << QStringList() << QStringList{u"e.tar.gz"_s};
        QTest::newRow("broken") << QStringList{u"[a"_s} << QStringList{u"nada"_s} << QStringList();
    }
    void filters()
    {
        QFETCH(const QStringList, patterns);
        QFETCH(const QStringList, types);
        const FileFilter filter{.patterns = patterns, .types = types};
        QStringList taken;
        for (const QString &name : {u"a.png"_s, u"B.PNG"_s, u"c.jpg"_s, u"d.txt"_s, u"e.tar.gz"_s, u"nada"_s}) {
            if (filter.takes(name)) {
                taken.append(name);
            }
        }
        QTEST(taken, "taken");
    }
    // A regular expression would take years.
    void patternThatNeverEnds()
    {
        const FileFilter filter{.patterns = {u"*a"_s.repeated(40) + u'b'}};
        QElapsedTimer time;
        time.start();
        for (int i = 0; i < 1000; ++i) {
            QVERIFY(!filter.takes(QString(250, u'a')));
        }
        QVERIFY(time.elapsed() < 3000);
        QVERIFY((FileFilter{.patterns = {u"*a"_s.repeated(40)}}).takes(QString(250, u'a')));
    }
    // The "All files" of Firefox and of others is the same as no filter.
    void everyFile()
    {
        QVERIFY(FileFilter{}.takesAll());
        QVERIFY((FileFilter{.patterns = {u"*"_s}}).takesAll());
        QVERIFY((FileFilter{.types = {u"*/*"_s}}).takesAll());
        QVERIFY((FileFilter{.patterns = {u"*"_s}}).takes(u"sem extensão"_s));
        QVERIFY(!(FileFilter{.patterns = {u"*.*"_s}}).takesAll());
        QVERIFY(!(FileFilter{.types = {u"image/*"_s}}).takesAll());
    }

    void namesOfFilters()
    {
        QCOMPARE((FileFilter{.name = u"Imagens"_s, .patterns = {u"*.png"_s}}).text(), u"Imagens"_s);
        QCOMPARE((FileFilter{.patterns = {u"*.png"_s, u"*.jpg"_s}}).text(), u"*.png, *.jpg"_s);
        QVERIFY(!(FileFilter{.types = {u"image/png"_s}}).text().isEmpty());
        QCOMPARE((FileFilter{.types = {u"nada/disso"_s}}).text(), u"nada/disso"_s);
    }

    // Only what can be chosen is in the list. Folders are the way to the rest.
    void listFollowsTheFilter()
    {
        FolderModel files;
        files.setFolder(m_home.url(u"home/mesa"_s));
        QTRY_VERIFY(!files.isLoading());
        QCOMPARE(names(files), (QStringList{u"Pasta"_s, u"a.png"_s, u"b.txt"_s}));
        files.setFilter({.patterns = {u"*.png"_s}});
        QCOMPARE(names(files), (QStringList{u"Pasta"_s, u"a.png"_s}));
        m_home.write(u"home/mesa/c.png"_s);
        m_home.write(u"home/mesa/d.txt"_s);
        QTRY_COMPARE(names(files), (QStringList{u"Pasta"_s, u"a.png"_s, u"c.png"_s}));
        files.setOnlyFolders(true);
        QCOMPARE(names(files), QStringList{u"Pasta"_s});
        files.setOnlyFolders(false);
        files.setFilter({});
        QCOMPARE(files.count(), 5);
    }

    void oneFile()
    {
        FileChoice choice;
        begin(choice, {.kind = u"file"_s});
        QVERIFY(!choice.isReady());
        choice.setSelection({entry(u"a.png"_s)});
        QVERIFY(choice.isReady());
        choice.setSelection({entry(u"a.png"_s), entry(u"b.txt"_s)});
        choice.accept();
        // It asked for one, whatever the window lets a person select.
        QCOMPARE(chosen(), QList{url(u"a.png"_s)});
        QVERIFY(!choice.isReady());
    }
    void severalFiles()
    {
        FileChoice choice;
        begin(choice, {.kind = u"file"_s, .several = true});
        choice.setSelection({entry(u"a.png"_s), entry(u"Pasta"_s)});
        QVERIFY(!choice.isReady());
        choice.setSelection({entry(u"a.png"_s), entry(u"b.txt"_s)});
        choice.accept();
        QCOMPARE(chosen(), (QList{url(u"a.png"_s), url(u"b.txt"_s)}));
    }
    // To open a folder is to go there.
    void intoFolder()
    {
        FileChoice choice;
        begin(choice, {.kind = u"file"_s});
        const QSignalSpy entered(&choice, &FileChoice::entered);
        choice.setSelection({entry(u"Pasta"_s)});
        QVERIFY(choice.isReady());
        choice.accept();
        QCOMPARE(entered.count(), 1);
        QCOMPARE(entered[0][0].toUrl(), url(u"Pasta"_s));
        QCOMPARE(m_ends, 0);
    }
    void brokenOrInTheTrash()
    {
        QFile::link(u"nobody"_s, m_home.path(u"home/mesa/quebrado"_s));
        FileChoice choice;
        begin(choice, {.kind = u"file"_s});
        choice.setSelection({entry(u"quebrado"_s)});
        QVERIFY(!choice.isReady());
        FileEntry trashed = entry(u"a.png"_s);
        trashed.url = QUrl(u"trash:/0-a.png"_s);
        choice.setSelection({trashed});
        QVERIFY(!choice.isReady());
        begin(choice, {.kind = u"folder"_s});
        choice.setFolder(QUrl(u"trash:/"_s));
        QVERIFY(!choice.isReady());
    }

    void folder()
    {
        FileChoice choice;
        begin(choice, {.kind = u"folder"_s});
        // The one that is open.
        QVERIFY(choice.isReady());
        choice.accept();
        QCOMPARE(chosen(), QList{m_home.url(u"home/mesa"_s)});
        begin(choice, {.kind = u"folder"_s, .several = true});
        choice.setSelection({entry(u"Pasta"_s)});
        choice.accept();
        QCOMPARE(chosen(), QList{url(u"Pasta"_s)});
    }

    void save()
    {
        FileChoice choice;
        begin(choice, {.kind = u"save"_s, .name = u"Carta/1.txt"_s});
        QCOMPARE(choice.name(), u"Carta-1.txt"_s);
        choice.accept();
        QCOMPARE(chosen(), QList{url(u"Carta-1.txt"_s)});
        // Nothing is written here.
        QVERIFY(!QFile::exists(m_home.path(u"home/mesa/Carta-1.txt"_s)));
        begin(choice, {.kind = u"save"_s});
        for (const QString &bad : {u""_s, u"  "_s, u"."_s, u".."_s}) {
            choice.setName(bad);
            QVERIFY2(!choice.isReady(), qPrintable(bad));
        }
        choice.setName(u"../fora.txt"_s);
        choice.accept();
        const QUrl inside = chosen().value(0);
        QCOMPARE(inside.adjusted(QUrl::RemoveFilename | QUrl::StripTrailingSlash), m_home.url(u"home/mesa"_s));
    }
    // Never over something else without a yes.
    void saveOverAnother()
    {
        FileChoice choice;
        begin(choice, {.kind = u"save"_s, .name = u"novo.txt"_s});
        const QSignalSpy replacing(&choice, &FileChoice::replacing);
        // Another one is how a person says "this name", and a folder is not.
        choice.setSelection({entry(u"Pasta"_s)});
        QCOMPARE(choice.name(), u"novo.txt"_s);
        choice.setSelection({entry(u"b.txt"_s)});
        QCOMPARE(choice.name(), u"b.txt"_s);
        choice.accept();
        QCOMPARE(replacing.count(), 1);
        QCOMPARE(m_ends, 0);
        choice.replace();
        QCOMPARE(chosen(), QList{url(u"b.txt"_s)});
        // Also a link to nothing is something.
        QFile::link(u"nobody"_s, m_home.path(u"home/mesa/quebrado"_s));
        begin(choice, {.kind = u"save"_s, .name = u"quebrado"_s});
        choice.accept();
        QCOMPARE(replacing.count(), 2);
    }
    void saveWithTheNameOfAFolder()
    {
        FileChoice choice;
        begin(choice, {.kind = u"save"_s, .name = u"novo.txt"_s});
        const QSignalSpy entered(&choice, &FileChoice::entered);
        choice.setName(u"Pasta"_s);
        choice.accept();
        QCOMPARE(entered.count(), 1);
        QCOMPARE(choice.name(), u"novo.txt"_s);
        QCOMPARE(m_ends, 0);
    }
    void whereNobodyWrites()
    {
        const QString folder = m_home.path(u"home/mesa/Pasta"_s);
        QFile::setPermissions(folder, QFile::ReadOwner | QFile::ExeOwner);
        FileChoice choice;
        begin(choice, {.kind = u"save"_s, .name = u"novo.txt"_s});
        choice.setFolder(QUrl::fromLocalFile(folder));
        QVERIFY(choice.isClosed());
        QVERIFY(!choice.isReady());
        begin(choice, {.kind = u"folder"_s});
        choice.setFolder(QUrl::fromLocalFile(folder));
        QVERIFY(!choice.isClosed());
        QVERIFY(choice.isReady());
        QFile::setPermissions(folder, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    }

    // Nothing of what is there is lost, nor one of them behind another.
    void saveSeveral()
    {
        FileChoice choice;
        begin(choice,
              {.kind = u"saveIn"_s, .names = {u"b.txt"_s, u"b.txt"_s, u"c.txt"_s, u"../../fora.txt"_s, u"  "_s}});
        choice.accept();
        const QList<QUrl> files = chosen();
        QCOMPARE(files.size(), 5);
        QCOMPARE(files.first(3), (QList{url(u"b 2.txt"_s), url(u"b 3.txt"_s), url(u"c.txt"_s)}));
        for (const QUrl &file : files) {
            QCOMPARE(file.adjusted(QUrl::RemoveFilename | QUrl::StripTrailingSlash), m_home.url(u"home/mesa"_s));
            QVERIFY(!file.fileName().isEmpty());
        }
    }

    void moreOptions()
    {
        FileChoice choice;
        begin(choice, {.filters = {{.name = u"Todos"_s}, {.name = u"Imagens"_s, .patterns = {u"*.png"_s}}},
                       .filter = 9,
                       .options = {{.id = u"text"_s, .values = {u"utf8"_s, u"latin1"_s}, .value = u"utf8"_s},
                                   {.id = u"copy"_s, .value = u"false"_s}}});
        QCOMPARE(choice.filterIndex(), 1);
        QCOMPARE(choice.filterNames(), (QStringList{u"Todos"_s, u"Imagens"_s}));
        choice.setFilterIndex(-1);
        choice.setFilterIndex(2);
        QCOMPARE(choice.filter().name, u"Imagens"_s);
        choice.setFilterIndex(0);
        QCOMPARE(choice.filter().name, u"Todos"_s);
        choice.setOption(0, u"latin1"_s);
        choice.setOption(1, u"true"_s);
        choice.setOption(1, u"maybe"_s);
        choice.setOption(0, u"ascii"_s);
        choice.setOption(7, u"true"_s);
        QCOMPARE(choice.options().at(0).value, u"latin1"_s);
        QCOMPARE(choice.options().at(1).value, u"true"_s);
    }

    void canceledOnce()
    {
        FileChoice choice;
        begin(choice, {.kind = u"folder"_s});
        const QSignalSpy canceled(&choice, &FileChoice::canceled);
        choice.cancel();
        choice.cancel();
        choice.accept();
        QCOMPARE(canceled.count(), 1);
        QCOMPARE(m_ends, 0);
    }

private:
    [[nodiscard]] QUrl url(const QString &name) const
    {
        return m_home.url(u"home/mesa/"_s + name);
    }
    [[nodiscard]] FileEntry entry(const QString &name) const
    {
        return fileEntry(QFileInfo(m_home.path(u"home/mesa/"_s + name)));
    }
    [[nodiscard]] static QStringList names(const FileList &files)
    {
        QStringList names;
        for (int row = 0; row < files.count(); ++row) {
            names.append(files.entry(row).name);
        }
        return names;
    }
    void begin(FileChoice &choice, const FileRequest &request)
    {
        choice.disconnect(this);
        choice.setRequest({.kind = u"none"_s});
        choice.setRequest(request);
        choice.setFolder(m_home.url(u"home/mesa"_s));
        choice.setSelection({});
        m_ends = 0;
        m_chosen.clear();
        connect(&choice, &FileChoice::chosen, this, [this](const QList<QUrl> &files) {
            ++m_ends;
            m_chosen = files;
        });
    }
    [[nodiscard]] QList<QUrl> chosen() const
    {
        return m_ends == 1 ? m_chosen : QList<QUrl>();
    }

    const OwnHome &m_home;
    QList<QUrl> m_chosen;
    int m_ends = 0;
};

int main(int argc, char **argv)
{
    const OwnHome home;
    const QGuiApplication application(argc, argv);
    FileChoiceTest test(home);
    return QTest::qExec(&test, argc, argv);
}

#include "tst_file_choice.moc"
