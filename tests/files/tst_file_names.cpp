#include "file_clipboard.h"
#include "file_drag.h"
#include "file_preferences.h"
#include "file_texts.h"
#include "own_home.h"
#include "places.h"

#include <QClipboard>
#include <QMimeData>
#include <QTimeZone>

using namespace Orla;
using namespace Qt::StringLiterals;

// What a person reads and writes about files.
class FileNamesTest : public QObject
{
    Q_OBJECT

public:
    explicit FileNamesTest(const OwnHome &home) : m_home(home) {}

private Q_SLOTS:
    void cleanNames_data()
    {
        QTest::addColumn<QString>("written");
        QTest::addColumn<QString>("name");
        QTest::newRow("spaces") << u"  Nota.txt "_s << u"Nota.txt"_s;
        QTest::newRow("slashes") << u"Contas 1/2/3"_s << u"Contas 1-2-3"_s;
        QTest::newRow("this folder") << u"."_s << QString();
        QTest::newRow("folder above") << u".."_s << QString();
        QTest::newRow("empty") << u"   "_s << QString();
        QTest::newRow("control") << u"a\nb\tc"_s << u"a b c"_s;
        QTest::newRow("hidden") << u".nota"_s << u".nota"_s;
    }
    void cleanNames()
    {
        QFETCH(QString, written);
        QTEST(cleanFileName(written), "name");
    }
    void longNames()
    {
        // The file systems of Linux count bytes, and never cut a letter in the middle.
        const QString name = cleanFileName(QString(300, u'ã') + u".txt"_s);
        QVERIFY(name.toUtf8().size() <= 255);
        QVERIFY(!name.contains(QChar::ReplacementCharacter));
        QVERIFY2(name.endsWith(".txt"_L1), qPrintable(name));
    }

    void freeNames_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<bool>("folder");
        QTest::addColumn<QStringList>("taken");
        QTest::addColumn<QString>("free");
        QTest::newRow("nobody") << u"Nota.txt"_s << false << QStringList() << u"Nota.txt"_s;
        QTest::newRow("second") << u"Nota.txt"_s << false << QStringList{u"Nota.txt"_s} << u"Nota 2.txt"_s;
        QTest::newRow("third") << u"Nota.txt"_s << false << QStringList{u"Nota.txt"_s, u"Nota 2.txt"_s}
                               << u"Nota 3.txt"_s;
        QTest::newRow("folder with a dot")
            << u"Fotos 1.2024"_s << true << QStringList{u"Fotos 1.2024"_s} << u"Fotos 1.2024 2"_s;
        QTest::newRow("two ends") << u"cópia.tar.gz"_s << false << QStringList{u"cópia.tar.gz"_s}
                                  << u"cópia 2.tar.gz"_s;
        QTest::newRow("hidden") << u".perfil"_s << false << QStringList{u".perfil"_s} << u".perfil 2"_s;
    }
    void freeNames()
    {
        QFETCH(QString, name);
        QFETCH(bool, folder);
        QFETCH(QStringList, taken);
        QTEST(freeName(name, folder, [&taken](const QString &one) { return taken.contains(one); }), "free");
    }

    void dates()
    {
        FileTexts texts;
        texts.setNow(QDateTime(QDate(2026, 3, 10), QTime(15, 0)));
        const QLocale before;
        QLocale::setDefault(QLocale(u"pt_BR"_s));
        QCOMPARE(texts.date(QDateTime(QDate(2026, 3, 10), QTime(9, 41))), u"Today, 09:41"_s);
        QCOMPARE(texts.date(QDateTime(QDate(2026, 3, 9), QTime(18, 2))), u"Yesterday, 18:02"_s);
        QVERIFY(texts.date(QDateTime(QDate(2026, 3, 3), QTime(8, 0))).startsWith("3 mar"_L1));
        QCOMPARE(texts.date({}), QString());
        QLocale::setDefault(before);
    }

    void places()
    {
        const Places places;
        QStringList ids;
        for (const Place &place : places.all()) {
            ids.append(place.id);
        }
        QCOMPARE(ids, QStringList({u"home"_s, u"desktop"_s, u"documents"_s, u"downloads"_s, u"pictures"_s, u"videos"_s,
                                   u"music"_s, u"trash"_s}));
        const QUrl documents = m_home.url(u"home/Documentos"_s);
        QCOMPARE(places.folder(u"documents"_s), documents);
        QCOMPARE(places.placeOf(documents), u"documents"_s);
        QCOMPARE(places.placeOf(m_home.url(u"home/Documentos/Viagem"_s)), QString());
        QVERIFY(places.isPlace(documents));
        QVERIFY(!places.isPlace(m_home.url(u"home/Documentos/Viagem"_s)));
        QCOMPARE(Places::path(m_home.url(u"home/Documentos/Viagem"_s)), u"~/Documentos/Viagem"_s);
        QCOMPARE(Places::path(Places::home()), u"~"_s);
        QVERIFY(Places::same(m_home.url(u"home/Nova pasta"_s), QUrl(m_home.url(u"home/Nova pasta/"_s).toString())));
        QVERIFY(!Places::same({}, {}));
        QVERIFY(Places::isInside(m_home.url(u"home/a b/c"_s), m_home.path(u"home/a b"_s)));
        QVERIFY(Places::isInside(m_home.url(u"home/a b"_s), m_home.path(u"home/a b/"_s)));
        QVERIFY(!Places::isInside(m_home.url(u"home/a bc"_s), m_home.path(u"home/a b"_s)));
        QVERIFY(!Places::isInside(m_home.url(u"home"_s), {}));
        QVERIFY(Places::isInTrash(QUrl(u"trash:/0-Nota.txt"_s)));
        QCOMPARE(Places::parentOf(documents), Places::home());
        QCOMPARE(Places::parentOf(QUrl(u"file:///"_s)), QUrl());
    }
    void steps()
    {
        const auto names = [](const QVariantList &steps) {
            QStringList result;
            for (const QVariant &step : steps) {
                result.append(step.toMap().value(u"name"_s).toString());
            }
            return result;
        };
        const Places places;
        QCOMPARE(names(places.steps(m_home.url(u"home/Documentos/Viagem"_s))),
                 QStringList({u"Home"_s, u"Documents"_s, u"Viagem"_s}));
        QCOMPARE(names(places.steps(QUrl(u"file:///usr/share"_s))).last(), u"share"_s);
        QCOMPARE(names(places.steps(QUrl(u"file:///mnt/Fotos/Praia"_s), u"/mnt"_s, u"Pendrive"_s)),
                 QStringList({u"Pendrive"_s, u"Fotos"_s, u"Praia"_s}));
        QCOMPARE(names(places.steps(QUrl(u"trash:/"_s))), QStringList({u"Home"_s, u"Trash"_s}));
    }
    void writtenPaths()
    {
        QDir().mkpath(m_home.path(u"home/Documentos/Viagem"_s));
        const QUrl documents = m_home.url(u"home/Documentos"_s);
        const QUrl travel = m_home.url(u"home/Documentos/Viagem"_s);
        QCOMPARE(Places::find(u"~/Documentos/Viagem"_s, {}), travel);
        QCOMPARE(Places::find(u"viagem"_s, documents), travel);
        QCOMPARE(Places::find(u"../documentos/VIAGEM/"_s, documents), travel);
        QCOMPARE(Places::find(travel.toLocalFile(), {}), travel);
        QCOMPARE(Places::find(u".."_s, documents), Places::home());
        QCOMPARE(Places::find(u"nada"_s, documents), QUrl());
        // Two that fit are none, unless one of them is written exactly.
        QDir().mkpath(m_home.path(u"home/Documentos/viagem"_s));
        QCOMPARE(Places::find(u"Viagem"_s, documents), travel);
        QCOMPARE(Places::find(u"VIAGEM"_s, documents), QUrl());
    }

    // As the files of KDE and of GNOME write it, and as they read it.
    void clipboard()
    {
        const QList<QUrl> files{m_home.url(u"home/Documentos/Conta de água.pdf"_s), m_home.url(u"home/b.txt"_s)};
        const auto copied = FileClipboard::dataFor(files, false);
        QCOMPARE(copied->urls(), files);
        QCOMPARE(copied->text(), files[0].toLocalFile() + u'\n' + files[1].toLocalFile());
        QCOMPARE(copied->data(u"x-special/gnome-copied-files"_s),
                 "copy\n" + files[0].toEncoded() + '\n' + files[1].toEncoded());
        QVERIFY(!FileClipboard::isCut(*copied));
        const auto cut = FileClipboard::dataFor(files, true);
        QCOMPARE(cut->data(u"application/x-kde-cutselection"_s), "1");
        QVERIFY(cut->data(u"x-special/gnome-copied-files"_s).startsWith("cut\nfile:///"));
        QVERIFY(FileClipboard::isCut(*cut));

        FileClipboard clipboard;
        QSignalSpy changed(&clipboard, &FileClipboard::changed);
        clipboard.cutOut(files);
        QCOMPARE(clipboard.files(), files);
        QVERIFY(clipboard.isCut());
        auto *fromGnome = new QMimeData;
        fromGnome->setUrls({files[1]});
        fromGnome->setData(u"x-special/gnome-copied-files"_s, "cut\n" + files[1].toEncoded());
        QGuiApplication::clipboard()->setMimeData(fromGnome);
        QCOMPARE(clipboard.files(), {files[1]});
        QVERIFY(clipboard.isCut());
        QGuiApplication::clipboard()->setText(u"only a text"_s);
        QVERIFY(clipboard.files().isEmpty());
        QVERIFY(!clipboard.isCut());
        clipboard.copy(files);
        QVERIFY(!clipboard.isCut());
        clipboard.clear();
        QVERIFY(clipboard.files().isEmpty());
        QCOMPARE(changed.count(), 5);
        // An address of the web is not a file.
        auto *link = new QMimeData;
        link->setUrls({QUrl(u"https://example.org/a.txt"_s)});
        QGuiApplication::clipboard()->setMimeData(link);
        QVERIFY(clipboard.files().isEmpty());
    }

    // Every file that is there, or nothing: then the plain list has to do.
    void lines()
    {
        const QUrl here = m_home.url(u"home/a b.txt"_s);
        const QUrl accents = m_home.url(u"home/Documentos/Conta de água.pdf"_s);
        m_home.write(u"home/a b.txt"_s);
        m_home.write(u"home/Documentos/Conta de água.pdf"_s);
        const auto lines = [](const QList<QUrl> &files) {
            return QString::fromUtf8(FileClipboard::dataFor(files, false)->data(u"x-special/gnome-copied-files"_s));
        };
        QCOMPARE(FileClipboard::filesIn(lines({here, accents})), QList({here, accents}));
        QCOMPARE(FileClipboard::filesIn(u"cut\r\n"_s + QString::fromUtf8(here.toEncoded()) + u"\r\n"_s), QList({here}));
        QCOMPARE(FileClipboard::filesIn(lines({here, m_home.url(u"home/nobody"_s)})), QList<QUrl>());
        QCOMPARE(FileClipboard::filesIn(QString()), QList<QUrl>());
        QCOMPARE(FileClipboard::filesIn(u"copy"_s), QList<QUrl>());
        QCOMPARE(FileClipboard::filesIn(u"copy\nfile:///%zz"_s), QList<QUrl>());
        const QUrl trashed(u"trash:/0-a.txt"_s);
        QCOMPARE(FileClipboard::filesIn(lines({trashed})), QList({trashed}));
    }

    // Those that will leave are lighter in the window.
    void leaving()
    {
        FileClipboard clipboard;
        const QList<QUrl> files{m_home.url(u"home/a b.txt"_s)};
        clipboard.cutOut(files);
        QVERIFY(clipboard.leaves(files[0]));
        QVERIFY(!clipboard.leaves(m_home.url(u"home/other.txt"_s)));
        clipboard.copy(files);
        QVERIFY(!clipboard.leaves(files[0]));
        clipboard.clear();
    }

    void draggedAction_data()
    {
        QTest::addColumn<Qt::DropActions>("supported");
        QTest::addColumn<Qt::KeyboardModifiers>("keys");
        QTest::addColumn<bool>("isSameDisc");
        QTest::addColumn<Qt::DropAction>("action");
        const Qt::DropActions both = Qt::CopyAction | Qt::MoveAction;
        QTest::newRow("same disc") << both << Qt::KeyboardModifiers() << true << Qt::MoveAction;
        QTest::newRow("another disc") << both << Qt::KeyboardModifiers() << false << Qt::CopyAction;
        QTest::newRow("Control") << both << Qt::KeyboardModifiers(Qt::ControlModifier) << true << Qt::CopyAction;
        QTest::newRow("Shift") << both << Qt::KeyboardModifiers(Qt::ShiftModifier) << false << Qt::MoveAction;
        // A program that keeps its files, whatever the person holds.
        QTest::newRow("only a copy") << Qt::DropActions(Qt::CopyAction) << Qt::KeyboardModifiers(Qt::ShiftModifier)
                                     << true << Qt::CopyAction;
        QTest::newRow("only taken out") << Qt::DropActions(Qt::MoveAction) << Qt::KeyboardModifiers() << false
                                        << Qt::IgnoreAction;
    }
    void draggedAction()
    {
        QFETCH(Qt::DropActions, supported);
        QFETCH(Qt::KeyboardModifiers, keys);
        QFETCH(bool, isSameDisc);
        QTEST(FileDrag::choose(supported, keys, isSameDisc), "action");
    }
    void draggedPlace()
    {
        FileDrag drag;
        const int both = (Qt::CopyAction | Qt::MoveAction).toInt();
        const QUrl folder = m_home.url(u"home/Documentos"_s);
        const QUrl file = m_home.url(u"home/Documentos/a.txt"_s);
        const QUrl trash(u"trash:/"_s);
        m_home.write(u"home/Documentos/a.txt"_s);
        QCOMPARE(drag.actionFor({file}, both, m_home.url(u"home/Imagens"_s)), Qt::MoveAction);
        QVERIFY(FileDrag::changes({file}, Qt::MoveAction, m_home.url(u"home/Imagens"_s)));
        // Where it is already, it only gets another one with Control.
        QVERIFY(!FileDrag::changes({file}, Qt::MoveAction, folder));
        QVERIFY(FileDrag::changes({file}, Qt::CopyAction, folder));
        // A folder does not go into itself.
        QCOMPARE(drag.actionFor({folder}, both, folder), Qt::IgnoreAction);
        // The trash only takes what leaves, and gives back what leaves it.
        QCOMPARE(drag.actionFor({file}, both, trash), Qt::MoveAction);
        QCOMPARE(drag.actionFor({file}, Qt::CopyAction, trash), Qt::IgnoreAction);
        QCOMPARE(drag.actionFor({QUrl(u"trash:/0-a.txt"_s)}, both, folder), Qt::MoveAction);
        QCOMPARE(drag.actionFor({QUrl(u"trash:/0-a.txt"_s)}, both, trash), Qt::IgnoreAction);
        QCOMPARE(drag.actionFor({}, both, folder), Qt::IgnoreAction);
        QCOMPARE(drag.actionFor({file}, both, {}), Qt::IgnoreAction);
    }

    void preferences()
    {
        const auto config = [] {
            return KSharedConfig::openConfig(u"filestest"_s, KConfig::NoGlobals, QStandardPaths::GenericConfigLocation);
        };
        FilePreferences preferences(config());
        QCOMPARE(preferences.view(), u"grid"_s);
        QCOMPARE(preferences.sorting(), u"name"_s);
        QVERIFY(preferences.showsRecents() && preferences.showsInfo());
        QVERIFY(!preferences.opensWithOneClick() && !preferences.showsHidden());
        QSignalSpy changed(&preferences, &FilePreferences::changed);
        preferences.setView(u"list"_s);
        preferences.setSorting(u"date"_s);
        preferences.setHidden(true);
        QCOMPARE(changed.count(), 3);
        preferences.setSorting(u"color"_s);
        QCOMPARE(preferences.sorting(), u"date"_s);
        const FilePreferences again(config());
        QCOMPARE(again.view(), u"list"_s);
        QVERIFY(again.showsHidden());
        m_home.write(u"home/.config/filestest"_s, "[Files]\nView=wheel\nHidden=maybe\nOneClick=true\n");
        const KSharedConfig::Ptr damaged = config();
        damaged->reparseConfiguration();
        const FilePreferences read(damaged);
        QCOMPARE(read.view(), u"grid"_s);
        QVERIFY(!read.showsHidden());
        QVERIFY(read.opensWithOneClick());
    }

private:
    const OwnHome &m_home;
};

int main(int argc, char **argv)
{
    const OwnHome home;
    const QGuiApplication application(argc, argv);
    FileNamesTest test(home);
    return QTest::qExec(&test, argc, argv);
}

#include "tst_file_names.moc"
