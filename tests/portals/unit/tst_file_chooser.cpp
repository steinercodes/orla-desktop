#include "fake_workspace.h"
#include "file_chooser_portal.h"
#include "requests.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCall>
#include <QDBusPendingReply>
#include <QDir>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
constexpr auto place = "/org/freedesktop/portal/desktop"_L1;
constexpr auto interface = "org.freedesktop.impl.portal.FileChooser"_L1;
const QString application = u"org.example.Editor"_s;
} // namespace

// Spec 0027: what an application asks for and gets, over a real bus, with invented answers of the person.
class FileChooserTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        // Only to send it.
        qDBusRegisterMetaType<QByteArrayList>();
    }
    void init()
    {
        QVERIFY(m_home.isValid());
        m_config = KSharedConfig::openConfig(m_home.filePath(u"state%1"_s.arg(++m_round)), KConfig::SimpleConfig);
        m_folders = std::make_unique<LastFolders>(m_config);
        m_portal = std::make_unique<QObject>();
        new FileChooserPortal(
            m_choices, *m_folders,
            [this](FileChoice *choice, const QString &parent) {
                choice->setParent(&m_windows);
                m_open.append(choice);
                m_parent = parent;
                return m_canShow;
            },
            m_portal.get());
        QVERIFY(m_bus.registerObject(place, m_portal.get(), QDBusConnection::ExportAdaptors));
    }
    void cleanup()
    {
        qDeleteAll(m_windows.children());
        m_open.clear();
        m_canShow = true;
        m_bus.unregisterObject(place);
        m_portal.reset();
    }

    void opens()
    {
        const auto call = ask(u"OpenFile"_s, u"Abrir <b>foto</b>\nFake: "_s,
                              {{u"multiple"_s, true},
                               {u"accept_label"_s, u"_Import_ar__x"_s},
                               {u"current_folder"_s, m_home.path().toUtf8() + '\0'},
                               {u"filters"_s, filters()},
                               {u"current_filter"_s, QVariant::fromValue(filters().value<QList<PortalFilter>>()[1])}});
        const FileRequest &request = open().request();
        QCOMPARE(m_parent, u"wayland:abc"_s);
        QCOMPARE(request.kind, u"file"_s);
        QVERIFY(request.several);
        // Who asks comes first, in the words of Orla, and what it says is only text in one line.
        QVERIFY2(request.title.startsWith(u"org.example.Editor: Abrir <b>foto</b>"_s), qPrintable(request.title));
        QVERIFY(!request.title.contains(u'\n'));
        QCOMPARE(request.acceptText, u"Importar_x"_s);
        QCOMPARE(request.folder, QUrl::fromLocalFile(m_home.path()));
        QCOMPARE(request.filters.size(), 2);
        QCOMPARE(request.filters[0],
                 (FileFilter{.name = u"Imagens"_s, .patterns = {u"*.png"_s}, .types = {u"image/jpeg"_s}}));
        QCOMPARE(request.filter, 1);

        open().setFilterIndex(0);
        choose({u"a ç.png"_s, u"b.png"_s});
        const QVariantMap results = answer(call, PortalResponse::Success);
        QCOMPARE(results.value(u"uris"_s).toStringList(),
                 (QStringList{u"file://"_s + m_home.path() + u"/a%20%C3%A7.png"_s,
                              u"file://"_s + m_home.path() + u"/b.png"_s}));
        QCOMPARE(results.value(u"writable"_s), true);
        QCOMPARE(qdbus_cast<PortalFilter>(results.value(u"current_filter"_s)).name, u"Imagens"_s);
        QVERIFY(!results.contains(u"choices"_s));
    }
    // The next time it begins there, but only for this application, and never over what it asks for.
    void remembersTheFolder()
    {
        const QString used = m_home.filePath(u"usada"_s);
        QDir().mkpath(used);
        const auto call = ask(u"OpenFile"_s, {}, {});
        QCOMPARE(open().request().folder, QUrl());
        QCOMPARE(open().request().title, u"org.example.Editor: Choose a file"_s);
        write(u"usada/a.txt"_s);
        open().setFolder(QUrl::fromLocalFile(used));
        open().setSelection({fileEntry(QFileInfo(used + u"/a.txt"_s))});
        open().accept();
        answer(call, PortalResponse::Success);
        ask(u"OpenFile"_s, {}, {{u"directory"_s, true}});
        QCOMPARE(open().request().kind, u"folder"_s);
        QCOMPARE(open().request().folder, QUrl::fromLocalFile(used));
        ask(u"OpenFile"_s, {}, {{u"current_folder"_s, m_home.path().toUtf8() + '\0'}});
        QCOMPARE(open().request().folder, QUrl::fromLocalFile(m_home.path()));
        ask(u"OpenFile"_s, {}, {}, u"org.example.Other"_s);
        QCOMPARE(open().request().folder, QUrl());
        // Nobody else may know where one without a name was.
        const auto unknown = ask(u"OpenFile"_s, {}, {}, QString());
        QVERIFY(open().request().title.startsWith(u"An unidentified application: "_s));
        open().setFolder(QUrl::fromLocalFile(used));
        open().setSelection({fileEntry(QFileInfo(used + u"/a.txt"_s))});
        open().accept();
        answer(unknown, PortalResponse::Success);
        ask(u"OpenFile"_s, {}, {}, QString());
        QCOMPARE(open().request().folder, QUrl());
        QDir(used).removeRecursively();
        QCOMPARE(m_folders->of(application), QUrl());
    }

    void saves()
    {
        const auto call =
            ask(u"SaveFile"_s, u"Salvar"_s,
                {{u"current_file"_s, m_home.filePath(u"carta.txt"_s).toUtf8() + '\0'},
                 {u"choices"_s,
                  QVariant::fromValue(QList<PortalOption>{
                      {u"code"_s, u"Codificação"_s, {{u"utf8"_s, u"UTF-8"_s}, {u"l1"_s, u"Latin"_s}}, u"nada"_s},
                      {u"copy"_s, u"Cópia"_s, {}, u"true"_s}})}});
        QCOMPARE(open().request().kind, u"save"_s);
        QCOMPARE(open().name(), u"carta.txt"_s);
        QCOMPARE(open().request().folder, QUrl::fromLocalFile(m_home.path()));
        QCOMPARE(open().options()[0].value, u"utf8"_s); // It asked for one that does not exist.
        open().setOption(0, u"l1"_s);
        open().setFolder(QUrl::fromLocalFile(m_home.path()));
        open().accept();
        const QVariantMap results = answer(call, PortalResponse::Success);
        QCOMPARE(results.value(u"uris"_s).toStringList(), QStringList{u"file://"_s + m_home.path() + u"/carta.txt"_s});
        const auto more = qdbus_cast<QList<PortalPair>>(results.value(u"choices"_s));
        QCOMPARE(more.size(), 2);
        QCOMPARE(more[0].id + more[0].text + more[1].id + more[1].text, u"codel1copytrue"_s);
    }
    // R4: the same number, in the same order, and never over another.
    void savesSeveral()
    {
        write(u"a.txt"_s);
        const auto call =
            ask(u"SaveFiles"_s, {},
                {{u"files"_s,
                  QVariant::fromValue(QByteArrayList{QByteArray("a.txt\0", 6), QByteArray("../../b.txt\0", 12)})}});
        open().setFolder(QUrl::fromLocalFile(m_home.path()));
        open().accept();
        const QStringList files = answer(call, PortalResponse::Success).value(u"uris"_s).toStringList();
        QCOMPARE(files.size(), 2);
        QCOMPARE(files[0], u"file://"_s + m_home.path() + u"/a%202.txt"_s);
        QVERIFY(files[1].startsWith(u"file://"_s + m_home.path() + u'/'));
        QVERIFY(!QUrl(files[1]).path().contains(u"/../"_s));
        // A number that is not the same would mix them up.
        const auto many = ask(u"SaveFiles"_s, {}, {{u"files"_s, QVariant::fromValue(QByteArrayList(1001, "x"_ba))}},
                              application, false);
        answer(many, PortalResponse::Failed);
    }

    // R6: every end without a file, and only one answer.
    void endsWithoutFiles()
    {
        const auto given = ask(u"OpenFile"_s, {}, {});
        open().cancel();
        QVERIFY(answer(given, PortalResponse::Cancelled).isEmpty());
        // The application closes the request.
        const auto closed = ask(u"OpenFile"_s, {}, {});
        const QSignalSpy gone(&open(), &FileChoice::canceled);
        m_client.asyncCall(QDBusMessage::createMethodCall(m_bus.baseService(), handle(m_asked),
                                                          u"org.freedesktop.impl.portal.Request"_s, u"Close"_s));
        answer(closed, PortalResponse::Cancelled);
        QCOMPARE(gone.count(), 1);
        // The service of the portals is gone.
        QVERIFY(m_client.registerService(u"org.freedesktop.portal.Desktop"_s));
        const auto lost = ask(u"OpenFile"_s, {}, {});
        QVERIFY(m_client.unregisterService(u"org.freedesktop.portal.Desktop"_s));
        answer(lost, PortalResponse::Cancelled);
        // The window could not be made.
        m_canShow = false;
        answer(ask(u"OpenFile"_s, {}, {}, application, false), PortalResponse::Failed);
    }

    // R7: too many of one application, and what makes no sense.
    void limits()
    {
        for (int i = 0; i < FileChooserPortal::mostOfOne; ++i) {
            ask(u"OpenFile"_s, {}, {});
        }
        answer(ask(u"OpenFile"_s, {}, {}, application, false), PortalResponse::Failed);
        ask(u"OpenFile"_s, {}, {}, u"org.example.Other"_s);
        delete m_open.takeFirst();
        ask(u"OpenFile"_s, {}, {});
    }
    void nonsense_data()
    {
        QTest::addColumn<QVariantMap>("options");
        QTest::newRow("types") << QVariantMap{{u"filters"_s, 7},           {u"choices"_s, u"x"_s},
                                              {u"current_filter"_s, true}, {u"current_folder"_s, u"/tmp"_s},
                                              {u"multiple"_s, u"nada"_s},  {u"accept_label"_s, 3.5}};
        QTest::newRow("other signature") << QVariantMap{
            {u"filters"_s, QVariant::fromValue(QList<PortalPair>{{u"a"_s, u"b"_s}})}};
        QTest::newRow("folders") << QVariantMap{{u"current_folder"_s, "relative/folder"_ba}};
        QTest::newRow("no folder") << QVariantMap{{u"current_folder"_s, "/etc/passwd"_ba}};
        QTest::newRow("long") << QVariantMap{{u"accept_label"_s, QString(100'000, u'x')},
                                             {u"current_name"_s, QString(100'000, u'x')}};
        QList<PortalFilter> many;
        for (int i = 0; i < 5000; ++i) {
            many.append({u"filtro"_s, {{0, QString(3000, u'*')}, {9, u"x"_s}}});
        }
        QTest::newRow("many") << QVariantMap{{u"filters"_s, QVariant::fromValue(many)}};
    }
    void nonsense()
    {
        QFETCH(const QVariantMap, options);
        for (const QString &method : {u"OpenFile"_s, u"SaveFile"_s}) {
            const auto call = ask(method, QString(100'000, u'y'), options);
            const FileRequest &request = open().request();
            QCOMPARE(request.folder, QUrl());
            QVERIFY(request.title.size() < 300);
            QVERIFY(request.acceptText.size() <= 40);
            QVERIFY(open().name().size() <= 255);
            QVERIFY(request.filters.size() <= 100);
            QVERIFY(request.options.isEmpty());
            for (const FileFilter &filter : request.filters) {
                QVERIFY(filter.patterns.isEmpty() && filter.types.isEmpty());
            }
            open().cancel();
            answer(call, PortalResponse::Cancelled);
        }
    }

private:
    [[nodiscard]] static QVariant filters()
    {
        return QVariant::fromValue(
            QList<PortalFilter>{{u"Imagens"_s, {{0, u"*.png"_s}, {1, u"image/jpeg"_s}}}, {u"Tudo"_s, {{0, u"*"_s}}}});
    }
    [[nodiscard]] static QString handle(int number)
    {
        return u"/org/freedesktop/portal/desktop/request/test/"_s + QString::number(number);
    }
    void write(const QString &name) const
    {
        QFile file(m_home.filePath(name));
        QVERIFY(file.open(QIODevice::WriteOnly));
    }
    [[nodiscard]] FileChoice &open()
    {
        return *m_open.constLast();
    }
    // The person chooses these, which are made for it.
    void choose(const QStringList &names)
    {
        QList<FileEntry> entries;
        for (const QString &name : names) {
            write(name);
            entries.append(fileEntry(QFileInfo(m_home.filePath(name))));
        }
        open().setFolder(QUrl::fromLocalFile(m_home.path()));
        open().setSelection(entries);
        open().accept();
    }
    QDBusPendingCall ask(const QString &method, const QString &title, const QVariantMap &options,
                         const QString &who = application, bool isShown = true)
    {
        QDBusMessage message = QDBusMessage::createMethodCall(m_bus.baseService(), place, interface, method);
        message << QVariant::fromValue(QDBusObjectPath(handle(++m_asked))) << who << u"wayland:abc"_s << title
                << options;
        const qsizetype before = m_open.size();
        const QDBusPendingCall call = m_client.asyncCall(message);
        if (isShown && !QTest::qWaitFor([&] { return m_open.size() > before; }, 3000)) {
            QTest::qFail("nothing was shown", __FILE__, __LINE__);
        }
        return call;
    }
    static QVariantMap answer(const QDBusPendingCall &call, PortalResponse wanted)
    {
        const QDBusPendingReply<uint, QVariantMap> reply = call;
        if (!QTest::qWaitFor([&] { return reply.isFinished(); }, 3000)) {
            QTest::qFail("no answer", __FILE__, __LINE__);
            return {};
        }
        if (reply.isError() || reply.argumentAt<0>() != static_cast<uint>(wanted)) {
            QTest::qFail(
                qPrintable(u"%1 %2"_s.arg(reply.error().message()).arg(reply.isError() ? 99 : reply.argumentAt<0>())),
                __FILE__, __LINE__);
            return {};
        }
        return reply.argumentAt<1>();
    }

    QTemporaryDir m_home;
    FakeWorkspace m_workspace;
    AppCatalog m_catalog;
    Choices m_choices{m_workspace, m_catalog};
    KSharedConfig::Ptr m_config;
    std::unique_ptr<LastFolders> m_folders;
    std::unique_ptr<QObject> m_portal;
    QObject m_windows;
    QList<FileChoice *> m_open;
    QString m_parent;
    QDBusConnection m_bus = QDBusConnection::sessionBus();
    QDBusConnection m_client = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"client"_s);
    int m_asked = 0;
    int m_round = 0;
    bool m_canShow = true;
};

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    const QGuiApplication application(argc, argv);
    FileChooserTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_file_chooser.moc"
