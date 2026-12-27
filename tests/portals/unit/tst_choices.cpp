#include "active_share.h"
#include "choices.h"
#include "fake_workspace.h"

#include <QAbstractItemModelTester>
#include <QDir>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Orla;
using namespace Qt::StringLiterals;

class ChoicesTest : public QObject
{
    Q_OBJECT

    static WindowInfo window(const QString &id, const QString &title, const QStringList &desktops = {})
    {
        return {
            .id = id, .application = u"meeting"_s, .title = title, .desktops = desktops, .geometry = {0, 0, 640, 480}};
    }
    static QStringList names(ItemModel<Choice> &model)
    {
        QStringList result;
        for (const Choice &one : model.items()) {
            result.append(one.detail.isEmpty() ? one.name : one.name + " | "_L1 + one.detail);
        }
        return result;
    }

    AppCatalog m_catalog;

private Q_SLOTS:
    void namesTheApplications()
    {
        FakeWorkspace workspace;
        const Choices choices(workspace, m_catalog);
        QCOMPARE(choices.nameOf(u"meeting"_s), u"Meetings"_s);
        QCOMPARE(choices.application(u"meeting"_s).value_or(Choice()).icon, u"meeting-icon"_s);
        QVERIFY(choices.isInMenu(u"meeting"_s));
        // One that only opens files.
        QCOMPARE(choices.nameOf(u"viewer"_s), u"Viewer"_s);
        QVERIFY(!choices.isInMenu(u"viewer"_s));
        // The portal service knows its id, and nobody knows more.
        QCOMPARE(choices.nameOf(u"org.gone.App"_s), u"org.gone.App"_s);
        QVERIFY(!choices.application(u"org.gone.App"_s));
        QCOMPARE(choices.nameOf({}), u"An unidentified application"_s);
        QVERIFY(choices.nameOf(QString(5000, u'x')).size() <= 200);
    }

    void windowsFollowTheCompositor()
    {
        FakeWorkspace workspace;
        workspace.open = {window(u"a"_s, u"Monday"_s)};
        Choices choices(workspace, m_catalog);
        const QAbstractItemModelTester tester(choices.windows());
        const QSignalSpy resets(choices.windows(), &QAbstractItemModel::modelReset);
        QCOMPARE(names(*choices.windows()), QStringList{u"Monday | Meetings"_s});
        workspace.open = {window(u"a"_s, u"Tuesday"_s), window(u"b"_s, {})};
        Q_EMIT workspace.changed();
        QCOMPARE(names(*choices.windows()), QStringList({u"Tuesday | Meetings"_s, u"Meetings"_s}));
        workspace.open = {};
        Q_EMIT workspace.changed();
        QCOMPARE(choices.windows()->rowCount(), 0);
        QCOMPARE(resets.size(), 0);
    }

    // Nobody can tell two windows with the same name apart, and would show the wrong one.
    void sameNamesHaveMore()
    {
        FakeWorkspace workspace;
        workspace.open = {window(u"a"_s, u"Room"_s, {u"one"_s}), window(u"b"_s, u"Room"_s, {u"two"_s}),
                          window(u"c"_s, u"Room"_s), window(u"d"_s, u"Other"_s, {u"one"_s})};
        workspace.open[1].geometry.setWidth(800);
        Choices choices(workspace, m_catalog);
        QCOMPARE(names(*choices.windows()),
                 QStringList({u"Room | 640 × 480, Desktop 1"_s, u"Room | 800 × 480, Desktop 2"_s, u"Room | 640 × 480"_s,
                              u"Other | Meetings"_s}));
    }

    // Titles come from the applications.
    void titlesAreOnlyOneLine()
    {
        FakeWorkspace workspace;
        workspace.open = {window(u"a"_s, u"Two\nlines \u202Eback"_s), window(u"b"_s, QString(9000, u'x'))};
        Choices choices(workspace, m_catalog);
        QCOMPARE(choices.windows()->items().at(0).name, u"Two lines back"_s);
        QVERIFY(choices.windows()->items().at(1).name.size() <= 200);
    }

    // The dialog may still hold a choice that stopped existing, or that was never offered.
    void findsOnlyWhatExistsAndWasOffered()
    {
        FakeWorkspace workspace;
        workspace.open = {window(u"a"_s, u"Monday"_s)};
        Choices choices(workspace, m_catalog);
        choices.setMonitors({{.id = u"DP-1"_s, .kind = ChoiceKind::Monitor, .name = u"DP-1"_s}});
        QCOMPARE(choices.find(u"DP-1"_s, ChoiceKind::Monitor).value_or(Choice()).name, u"DP-1"_s);
        QVERIFY(!choices.find(u"DP-1"_s, ChoiceKind::Window));
        QCOMPARE(choices.find(u"a"_s, ChoiceKind::Monitor | ChoiceKind::Window).value_or(Choice()).name, u"Monday"_s);
        QVERIFY(!choices.find(u"a"_s, ChoiceKind::Monitor));
        workspace.open = {};
        Q_EMIT workspace.changed();
        QVERIFY(!choices.find(u"a"_s, ChoiceKind::Window));
        choices.setMonitors({});
        QCOMPARE(choices.monitors()->rowCount(), 0);
    }

    void listsActiveSharesUntilTheyEnd()
    {
        ActiveShares shares;
        const QAbstractItemModelTester tester(shares.all());
        const QSignalSpy stops(&shares, &ActiveShares::stopRequested);
        const QSignalSpy changes(&shares, &ActiveShares::changed);
        shares.add({.id = u"/s/1"_s, .application = u"Firefox"_s, .source = u"DP-1"_s});
        shares.add({.id = u"/s/2"_s, .application = u"Notes"_s, .source = u"News"_s});
        QCOMPARE(shares.count(), 2);
        shares.stop(u"/s/1"_s);
        QCOMPARE(stops, (QList<QVariantList>{{u"/s/1"_s}}));
        QCOMPARE(shares.count(), 2);
        shares.remove(u"/s/1"_s);
        shares.remove(u"/s/unknown"_s);
        QCOMPARE(shares.all()->items().constFirst().application, u"Notes"_s);
        QCOMPARE(changes.size(), 3);
    }
};

int main(int argc, char **argv)
{
    const QTemporaryDir directory;
    for (const char *name : {"DATA_HOME", "CONFIG_HOME", "CACHE_HOME", "DATA_DIRS", "CONFIG_DIRS"}) {
        qputenv(QByteArray("XDG_").append(name).constData(),
                QFile::encodeName(directory.filePath(QString::fromLatin1(name))));
    }
    // Before the list of applications is read.
    const QString entries = directory.filePath(u"DATA_HOME/applications"_s);
    const auto write = [&entries](const QString &id, const QByteArray &content) {
        QFile file(entries + u'/' + id + ".desktop"_L1);
        return file.open(QIODevice::WriteOnly) &&
               file.write("[Desktop Entry]\nType=Application\nExec=/bin/true\n" + content) > 0;
    };
    if (!QDir().mkpath(entries) || !write(u"meeting"_s, "Name=Meetings\nIcon=meeting-icon\n") ||
        !write(u"viewer"_s, "Name=Viewer\nNoDisplay=true\n")) {
        return 1;
    }
    const QGuiApplication application(argc, argv);
    ChoicesTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_choices.moc"
