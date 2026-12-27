#include "desktop.h"
#include "fake_registry.h"
#include "preference_copy.h"
#include "shortcut_table.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Orla;
using namespace Qt::StringLiterals;

// Spec 0027: a copy of the preferences comes back equal, and a file that is not one, or not whole, harms nothing.
class PreferenceCopyTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init()
    {
        m_home = std::make_unique<QTemporaryDir>();
        m_config = open(u"orlarc"_s);
        auto registry = std::make_unique<FakeRegistry>();
        m_registry = registry.get();
        for (const Shortcut &shortcut : shortcutTable(digitRow({}))) {
            m_registry->setKeys(shortcut.action, shortcut.keys);
        }
        m_keys = std::make_unique<ShortcutList>(std::move(registry), digitRow({}));
        m_copy = std::make_unique<PreferenceCopy>(m_config, m_keys.get());
    }

    // R10: all of what a person can choose, and nothing that is only of this account or computer.
    void comesBackEqual()
    {
        write(u"Appearance"_s, {{u"Theme"_s, u"dark"_s}, {u"Glass"_s, u"30"_s}, {u"CustomAccent"_s, u"#102030"_s}});
        write(u"Desktop"_s, {{u"BarPosition"_s, u"bottom"_s}, {u"Seconds"_s, u"true"_s}});
        write(u"Files"_s, {{u"OneClick"_s, u"true"_s}, {u"View"_s, u"list"_s}});
        write(u"Notices"_s, {{u"Quiet"_s, u"true"_s}, {u"Known"_s, u"[\"private.desktop\"]"_s}});
        write(u"Account"_s, {{u"Face"_s, u"sol"_s}});
        write(u"Radios"_s, {{u"Airplane"_s, u"true"_s}});
        QVERIFY(m_keys->choose(u"terminal"_s, QKeySequence(u"Meta+J"_s)));
        // Two that changed places.
        QVERIFY(m_keys->choose(u"launch"_s, QKeySequence(u"Meta+T"_s)));
        QVERIFY(m_keys->choose(u"terminal"_s, QKeySequence(u"Meta+K"_s)));
        const auto shown = [this] {
            return QList{m_keys->customized(), m_keys->keys(u"launch"_s), m_keys->keys(u"terminal"_s)};
        };
        const QList<QStringList> keys = shown();
        QCOMPARE(keys[0].size(), 2);

        const QUrl file = store();
        QCOMPARE(QFileInfo(file.toLocalFile()).permissions() & (QFile::ReadGroup | QFile::ReadOther),
                 QFile::Permissions());
        const QByteArray text = read(file);
        QVERIFY(!text.contains("private.desktop"));
        QVERIFY(!text.contains("Face"));
        QVERIFY(!text.contains("Airplane"));

        const QHash<QString, Entries> before = everything();
        QSignalSpy restored(m_copy.get(), &PreferenceCopy::restored);
        m_copy->restore();
        QCOMPARE(restored.count(), 1);
        QVERIFY(everything() != before);
        QVERIFY(m_keys->ownKeys().isEmpty());
        // What only this computer has is not a preference.
        QCOMPARE(m_config->group(u"Notices"_s).readEntry("Known"), u"[\"private.desktop\"]"_s);
        QCOMPARE(m_config->group(u"Account"_s).readEntry("Face"), u"sol"_s);

        QSignalSpy brought(m_copy.get(), &PreferenceCopy::brought);
        QVERIFY(m_copy->look(file));
        // Nothing until the person says so.
        QVERIFY(everything() != before);
        m_copy->bring();
        QCOMPARE(brought.count(), 1);
        QCOMPARE(brought[0][0].toInt(), 0);
        QCOMPARE(everything(), before);
        QCOMPARE(shown(), keys);
        // And they are in the file, for the other programs and the next session.
        QCOMPARE(KConfig(m_home->filePath(u"orlarc"_s), KConfig::SimpleConfig).group(u"Files"_s).readEntry("View"),
                 u"list"_s);
        // Only once for each time that somebody looks.
        m_copy->bring();
        QCOMPARE(brought.count(), 1);
    }
    // An older copy stays, whatever its name is.
    void neverOverAnother()
    {
        QCOMPARE(QFileInfo(store().toLocalFile()).fileName(), u"Minha cópia.json"_s);
        QCOMPARE(QFileInfo(store().toLocalFile()).fileName(), u"Minha cópia 2.json"_s);
        QSignalSpy failed(m_copy.get(), &PreferenceCopy::failed);
        QSignalSpy saved(m_copy.get(), &PreferenceCopy::saved);
        m_copy->save(QUrl::fromLocalFile(u"/nada/disso"_s), u"a.json"_s);
        m_copy->save(QUrl(u"https://example.org"_s), u"a.json"_s);
        QCOMPARE(failed.count(), 2);
        QCOMPARE(saved.count(), 0);
    }
    void keepsOwnStyles()
    {
        Desktop desktop;
        desktop.ownStyles = {{.name = u"Meu"_s}};
        write(u"Desktop"_s, desktop.entries());
        m_copy->restore();
        QCOMPARE(Desktop::read(m_config->group(u"Desktop"_s)).ownStyles.size(), 1);
    }

    // Spec 0040: the default values are not a reason to welcome the person again, and a copy says nothing about it.
    void keepsThatThePersonWasWelcomed()
    {
        Desktop desktop;
        desktop.welcomed = true;
        write(u"Desktop"_s, desktop.entries());
        m_copy->restore();
        QVERIFY(Desktop::read(m_config->group(u"Desktop"_s)).welcomed);
        QFile file(store().toLocalFile());
        QVERIFY(file.open(QIODevice::ReadOnly));
        QVERIFY(!file.readAll().contains("Welcomed"));
    }

    void notOne_data()
    {
        QTest::addColumn<QByteArray>("text");
        QTest::newRow("empty") << QByteArray();
        QTest::newRow("cut") << QByteArray(R"({"kind": "org.orla.preferences", "format": 1, "prefer)");
        QTest::newRow("list") << QByteArray("[1, 2]");
        QTest::newRow("other") << QByteArray(
            R"({"name": "package", "preferences": {"Appearance": {"Theme": "dark"}}})");
        QTest::newRow("bytes") << QByteArray(5000, '\xff');
        QTest::newRow("without values") << QByteArray(
            R"({"kind": "org.orla.preferences", "format": 1, "preferences": {}})");
        QTest::newRow("only strange ones") << QByteArray(
            R"({"kind": "org.orla.preferences", "format": 1, "preferences": {"Appearance": {"Theme": "purple", "X": "y"}, "Lock": 7}})");
        QTest::newRow("deep") << QByteArray(200000, '[');
        QTest::newRow("huge")
            << QByteArray(
                   R"({"kind": "org.orla.preferences", "format": 1, "preferences": {"Appearance": {"Theme": "dark"}}})") +
                   QByteArray(PreferenceCopy::longest, ' ');
    }
    void notOne()
    {
        QFETCH(const QByteArray, text);
        const QHash<QString, Entries> before = everything();
        QSignalSpy failed(m_copy.get(), &PreferenceCopy::failed);
        QVERIFY(!m_copy->look(file(text)));
        QCOMPARE(failed.count(), 1);
        m_copy->bring();
        QCOMPARE(everything(), before);
    }
    void notAFile()
    {
        QSignalSpy failed(m_copy.get(), &PreferenceCopy::failed);
        QVERIFY(!m_copy->look(QUrl::fromLocalFile(m_home->path())));
        QVERIFY(!m_copy->look(QUrl::fromLocalFile(u"/dev/zero"_s)));
        QVERIFY(!m_copy->look(QUrl(u"https://example.org/a.json"_s)));
        QCOMPARE(failed.count(), 3);
    }

    // Of another version, or changed by hand: what makes sense comes, and the person knows about the rest.
    void onlyWhatMakesSense()
    {
        // With the other quotes, because moc cannot read a text of many lines.
        QByteArray text("{'kind': 'org.orla.preferences', 'format': 9, 'preferences': {"
                        "'Appearance': {'Theme': 'dark', 'Glass': '9000', 'TextScale': 110, 'Future': 'yes'},"
                        "'Desktop': {'Pins': '$(touch /tmp/x)', 'Gap': '14'},"
                        "'Unknown': {'A': 'b'}, 'Account': {'Face': 'lua'}, 'Notices': {'Known': 'a.desktop'},"
                        "'Shortcuts': {'terminal': 'Meta+J', 'launch': 'Ctrl+C', 'nothing': 'Meta+U',"
                        " 'close': 'Meta+O', 'overview': ''}}}");
        const QUrl copy = file(text.replace('\'', '"'));
        m_registry->owned[u"Of another program"_s] = {QKeySequence(u"Meta+O"_s)};
        QVERIFY(m_copy->look(copy));
        QSignalSpy brought(m_copy.get(), &PreferenceCopy::brought);
        m_copy->bring();
        const KConfigGroup look = m_config->group(u"Appearance"_s);
        QCOMPARE(look.readEntry("Theme"), u"dark"_s);
        QVERIFY(!look.hasKey("Glass"));
        QVERIFY(!look.hasKey("TextScale"));
        QVERIFY(!look.hasKey("Future"));
        QVERIFY(!m_config->group(u"Desktop"_s).hasKey("Pins"));
        QCOMPARE(m_config->group(u"Desktop"_s).readEntry("Gap"), u"14"_s);
        QVERIFY(!m_config->hasGroup(u"Unknown"_s));
        QVERIFY(!m_config->hasGroup(u"Account"_s));
        QVERIFY(!m_config->group(u"Notices"_s).hasKey("Known"));
        // The key of another program stays with it, and the action keeps the one that it had.
        QCOMPARE(m_keys->ownKeys().keys(), QStringList{u"terminal"_s});
        QCOMPARE(m_registry->owned[u"Of another program"_s].size(), 1);
        QVERIFY(!m_keys->keys(u"close"_s).isEmpty());
        QCOMPARE(brought[0][0].toInt(), 5 + 4);
    }
    // Without a compositor there are no keys, and the rest still comes.
    void withoutShortcuts()
    {
        m_registry->available = false;
        QVERIFY(!m_copy->text().contains("Shortcuts"));
        QVERIFY(m_copy->look(file(m_copy->text())));
        const PreferenceCopy alone(m_config, nullptr);
        QVERIFY(!alone.text().contains("Shortcuts"));
    }
    void whenItCannotBeStored()
    {
        const QUrl copy =
            file(R"({"kind": "org.orla.preferences", "format": 1, "preferences": {"Appearance": {"Theme": "dark"}}})");
        QVERIFY(m_copy->look(copy));
        QVERIFY(QFile::setPermissions(m_home->path(), QFile::ReadOwner | QFile::ExeOwner));
        QSignalSpy failed(m_copy.get(), &PreferenceCopy::failed);
        QSignalSpy brought(m_copy.get(), &PreferenceCopy::brought);
        m_copy->bring();
        QFile::setPermissions(m_home->path(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        QCOMPARE(failed.count(), 1);
        QCOMPARE(brought.count(), 0);
        QVERIFY(!m_config->group(u"Appearance"_s).hasKey("Theme"));
    }

private:
    [[nodiscard]] KSharedConfig::Ptr open(const QString &name) const
    {
        return KSharedConfig::openConfig(m_home->filePath(name), KConfig::SimpleConfig);
    }
    // As another program does it: what is already in memory knows nothing of this.
    void write(const QString &group, const Entries &entries)
    {
        KConfig other(m_config->name(), KConfig::SimpleConfig);
        KConfigGroup values = other.group(group);
        for (const auto &[name, text] : entries) {
            values.writeEntry(name, text);
        }
        QVERIFY(other.syncNow());
    }
    [[nodiscard]] QHash<QString, Entries> everything() const
    {
        QHash<QString, Entries> result;
        const KConfig now(m_config->name(), KConfig::SimpleConfig);
        for (const PreferenceCopy::Group &group : PreferenceCopy::groups()) {
            result.insert(group.name, group.read(now.group(group.name)));
        }
        return result;
    }
    QUrl store()
    {
        const QSignalSpy saved(m_copy.get(), &PreferenceCopy::saved);
        m_copy->save(QUrl::fromLocalFile(m_home->path()), u"Minha cópia.json"_s);
        return saved.isEmpty() ? QUrl() : saved[0][0].toUrl();
    }
    [[nodiscard]] QUrl file(const QByteArray &text) const
    {
        QFile file(m_home->filePath(u"given.json"_s));
        if (!file.open(QIODevice::WriteOnly) || file.write(text) != text.size()) {
            qFatal("The file of the test was not written");
        }
        return QUrl::fromLocalFile(file.fileName());
    }
    static QByteArray read(const QUrl &url)
    {
        QFile file(url.toLocalFile());
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

    std::unique_ptr<QTemporaryDir> m_home;
    KSharedConfig::Ptr m_config;
    FakeRegistry *m_registry = nullptr;
    std::unique_ptr<ShortcutList> m_keys;
    std::unique_ptr<PreferenceCopy> m_copy;
};

QTEST_MAIN(PreferenceCopyTest)

#include "tst_preference_copy.moc"
