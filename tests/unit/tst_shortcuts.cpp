#include "appearance_settings.h"
#include "fake_registry.h"
#include "shortcuts.h"

#include <KConfigGroup>

#include <QDir>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QSet>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;
using Orla::ShortcutAction;
using Orla::Shortcuts;

class ShortcutsTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QVERIFY(qEnvironmentVariable("XDG_CONFIG_HOME").startsWith(QDir::tempPath()));
    }
    void init()
    {
        m_shortcuts.reset(); // It keeps the preferences open.
        QFile::remove(QDir(qEnvironmentVariable("XDG_CONFIG_HOME")).filePath(u"orlarc"_s));
        reopen();
    }

    void noKeyIsThereTwice()
    {
        QSet<QKeySequence> all;
        for (const Orla::Shortcut &shortcut : Orla::shortcutTable(Orla::digitRow({}))) {
            QVERIFY2(!shortcut.keys.isEmpty(), qPrintable(shortcut.action.name));
            for (const QKeySequence &key : shortcut.keys) {
                QVERIFY2(!all.contains(key), qPrintable(key.toString()));
                all.insert(key);
            }
        }
    }

    // Ctrl with a key belongs to the applications. Those for the sound, the light, the energy and the media do nothing
    // else.
    void everyKeyHasMetaOrAlt()
    {
        const QSet<QKeySequence> own{
            Qt::Key_VolumeUp,        Qt::Key_VolumeDown,           Qt::Key_VolumeMute, Qt::Key_MicMute,
            Qt::Key_MonBrightnessUp, Qt::Key_MonBrightnessDown,    Qt::Key_PowerOff,   Qt::Key_ScreenSaver,
            Qt::Key_MediaPlay,       Qt::Key_MediaTogglePlayPause, Qt::Key_MediaPause, Qt::Key_MediaStop,
            Qt::Key_MediaNext,       Qt::Key_MediaPrevious};
        for (const Orla::Shortcut &shortcut : Orla::shortcutTable(Orla::digitRow({}))) {
            for (const QKeySequence &key : shortcut.keys) {
                if (own.contains(key)) {
                    continue;
                }
                QVERIFY2(key[0].key() == Qt::Key_Meta ||
                             key[0].keyboardModifiers().testAnyFlags(Qt::MetaModifier | Qt::AltModifier),
                         qPrintable(key.toString()));
            }
        }
    }

    void keysAreAssignedOnce()
    {
        QVERIFY(m_shortcuts->assign());
        QCOMPARE(m_registry->owned[u"terminal"_s], QList{QKeySequence(u"Meta+T"_s)});
        QVERIFY(m_registry->owned[u"Edit Tiles"_s].isEmpty());
        QVERIFY(m_registry->owned[u"Window Maximize"_s].isEmpty());
        // The person chooses another key, which the next session keeps.
        const QHash owned = m_registry->owned;
        reopen();
        m_registry->owned = owned;
        m_registry->owned[u"terminal"_s] = {QKeySequence(u"Meta+Return"_s)};
        QVERIFY(m_shortcuts->assign());
        QCOMPARE(m_registry->changes, 0);
        QCOMPARE(m_shortcuts->text(u"terminal"_s), u"Meta Return"_s);
    }

    // The lock gives itself its keys, and is not always there.
    void keysOfTheLockAreItsOwn()
    {
        QVERIFY(m_shortcuts->assign());
        QVERIFY(!m_registry->owned.contains(u"Lock Session"_s));
        QCOMPARE(m_shortcuts->text(u"lock"_s), QString());
        m_registry->setKeys({.component = u"ksmserver"_s, .name = u"Lock Session"_s}, {QKeySequence(u"Meta+L"_s)});
        QCOMPARE(m_shortcuts->text(u"lock"_s), u"Meta L"_s);
    }

    // The key of the settings came with the second version of the table, that of the overview with the third, those of
    // the sound and the light with the fourth, that of the calendar with the fifth, and the button of energy with the
    // sixth, that of the files with the seventh, and those of the media with the eighth.
    void profileOfBeforeOnlyGetsTheNewKeys_data()
    {
        QTest::addColumn<int>("version");
        QTest::addColumn<QStringList>("fresh");
        const QStringList media{u"play"_s, u"pause"_s, u"stop"_s, u"next"_s, u"previous"_s};
        const QStringList levels{u"volUp"_s, u"volDown"_s, u"mute"_s, u"mic"_s, u"lightUp"_s, u"lightDown"_s};
        QTest::newRow("first") << 1
                               << QStringList{u"settings"_s, u"overview"_s, u"cal"_s, u"power"_s, u"files"_s} + levels +
                                      media;
        QTest::newRow("second") << 2 << QStringList{u"overview"_s, u"cal"_s, u"power"_s, u"files"_s} + levels + media;
        QTest::newRow("third") << 3 << QStringList{u"cal"_s, u"power"_s, u"files"_s} + levels + media;
        QTest::newRow("fourth") << 4 << QStringList{u"cal"_s, u"power"_s, u"files"_s} + media;
        QTest::newRow("fifth") << 5 << QStringList{u"power"_s, u"files"_s} + media;
        QTest::newRow("sixth") << 6 << QStringList{u"files"_s} + media;
        QTest::newRow("seventh") << 7 << media;
    }
    void profileOfBeforeOnlyGetsTheNewKeys()
    {
        QFETCH(const int, version);
        QFETCH(const QStringList, fresh);
        QVERIFY(m_shortcuts->assign());
        const QHash all = m_registry->owned;
        reopen(Orla::digitRow({}), version);
        m_registry->owned = all;
        for (const QString &action : fresh) {
            m_registry->owned.remove(action);
        }
        m_registry->owned[u"terminal"_s] = {QKeySequence(u"Meta+Return"_s)};
        QVERIFY(m_shortcuts->assign());
        QCOMPARE(m_registry->changes, fresh.size());
        for (const QString &action : fresh) {
            QCOMPARE(m_registry->owned[action], all[action]);
        }
        QCOMPARE(m_shortcuts->text(u"overview"_s), u"Meta Q"_s);
        QCOMPARE(m_shortcuts->text(u"terminal"_s), u"Meta Return"_s);
        QVERIFY(m_shortcuts->assign());
        QCOMPARE(m_registry->changes, fresh.size());
    }

    void digitsFollowTheKeyboard()
    {
        QVERIFY(m_shortcuts->assign());
        QCOMPARE(m_registry->owned[u"OrlaCarry2"_s], QList{QKeySequence(u"Meta+@"_s)});
        QHash owned = m_registry->owned;
        owned[u"OrlaCarry3"_s] = {QKeySequence(u"Meta+Z"_s)}; // By the person.
        Orla::DigitRow other = Orla::digitRow({});
        other[1].shifted = {Qt::Key_QuoteDbl};
        other[2].shifted = {Qt::Key_section};
        reopen(other);
        m_registry->owned = owned;
        QVERIFY(m_shortcuts->assign());
        QCOMPARE(m_registry->owned[u"OrlaCarry2"_s], QList{QKeySequence(u"Meta+\""_s)});
        QCOMPARE(m_registry->owned[u"OrlaCarry3"_s], QList{QKeySequence(u"Meta+Z"_s)});
        QCOMPARE(m_registry->owned[u"terminal"_s], QList{QKeySequence(u"Meta+T"_s)});
        const int changes = m_registry->changes;
        QVERIFY(m_shortcuts->assign());
        QCOMPARE(m_registry->changes, changes);
    }

    // Shift with 6 on the keyboard of Brazil.
    void deadKeySurvivesTheSession()
    {
        const QKeySequence key(Qt::MetaModifier | Qt::Key_Dead_Diaeresis);
        Orla::DigitRow digits = Orla::digitRow({});
        digits[5].shifted = {Qt::Key_Dead_Diaeresis};
        reopen(digits);
        QVERIFY(m_shortcuts->assign());
        for (int session = 0; session < 2; ++session) {
            const QHash stored = m_registry->stored();
            QVERIFY(stored[u"OrlaCarry6"_s] != QList{key});
            reopen(digits);
            m_registry->owned = stored;
            QVERIFY(m_shortcuts->assign());
            QCOMPARE(m_registry->owned[u"OrlaCarry6"_s], QList{key});
            QCOMPARE(m_registry->changes, 1);
        }
    }

    void missingActionIsTriedAgain()
    {
        m_registry->absent = u"OrlaGrid"_s;
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"did not get their keys.*OrlaGrid"_s));
        QVERIFY(!m_shortcuts->assign());
        QCOMPARE(m_registry->owned[u"terminal"_s], QList{QKeySequence(u"Meta+T"_s)});
        reopen();
        QVERIFY(m_shortcuts->assign());
        QCOMPARE(m_shortcuts->text(u"tile"_s), u"Meta G"_s);
    }

    // One key that cannot be given is no reason to forget what the person chose for the others.
    void missingActionKeepsWhatThePersonChose()
    {
        m_registry->absent = u"OrlaGrid"_s;
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"did not get their keys"_s));
        QVERIFY(!m_shortcuts->assign());
        QHash owned = m_registry->owned;
        owned[u"terminal"_s] = {QKeySequence(u"Meta+Return"_s)};
        for (int session = 0; session < 2; ++session) {
            reopen();
            m_registry->owned = owned;
            m_registry->absent = u"OrlaGrid"_s;
            QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"did not get their keys"_s));
            QVERIFY(!m_shortcuts->assign());
            QCOMPARE(m_registry->owned[u"terminal"_s], QList{QKeySequence(u"Meta+Return"_s)});
        }
        // Once it is there, it may already have other keys, by the person.
        reopen();
        owned[u"OrlaGrid"_s] = {QKeySequence(u"Meta+Y"_s)};
        m_registry->owned = owned;
        QVERIFY(m_shortcuts->assign());
        QCOMPARE(m_registry->owned, owned);
        reopen();
        m_registry->owned = owned;
        QVERIFY(m_shortcuts->assign());
        QCOMPARE(m_registry->changes, 0);
    }

    // In France, 6 and 8 without Shift are the signs that the design gives to the volume and to the light.
    void digitsWinOverTheSigns()
    {
        Orla::DigitRow digits = Orla::digitRow({});
        digits[5].plain = {Qt::Key_Minus};
        digits[7].plain = {Qt::Key_Underscore};
        reopen(digits);
        QVERIFY(m_shortcuts->assign());
        QCOMPARE(m_registry->owned[u"Switch to Desktop 6"_s], QList{QKeySequence(u"Meta+-"_s)});
        QCOMPARE(m_registry->owned[u"volDown"_s], QList{QKeySequence(Qt::Key_VolumeDown)});
        QVERIFY(!m_registry->owned[u"lightDown"_s].contains(QKeySequence(u"Meta+_"_s)));
    }

    void nothingHappensWithoutARegistry()
    {
        m_registry->available = false;
        QVERIFY(m_shortcuts->assign());
        QCOMPARE(m_registry->changes, 0);
        m_registry->available = true; // It is not taken as done.
        QVERIFY(m_shortcuts->assign());
        QVERIFY(m_registry->changes > 0);
    }

    void textIsTheOneOfThePrototype_data()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<QString>("text");
        QTest::newRow("letter") << u"Meta+X"_s << u"Meta X"_s;
        QTest::newRow("arrow") << u"Meta+Up"_s << u"Meta ↑"_s;
        QTest::newRow("page") << u"Meta+Shift+PgDown"_s << u"Meta Shift PgDn"_s;
        QTest::newRow("digit") << u"Meta+1"_s << u"Meta 1"_s;
        QTest::newRow("plus") << u"Meta+Ctrl+="_s << u"Meta Ctrl +"_s;
        QTest::newRow("minus") << u"Meta+Ctrl+-"_s << u"Meta Ctrl -"_s;
        QTest::newRow("comma") << u"Meta+,"_s << u"Meta ,"_s;
        QTest::newRow("alone") << u"Meta"_s << u"Meta"_s;
        QTest::newRow("none") << QString() << QString();
    }
    void textIsTheOneOfThePrototype()
    {
        QFETCH(const QString, key);
        QTEST(Orla::keyNames(QKeySequence::fromString(key)).join(u' '), "text");
    }

    void keyOfTheSessionIsNotOneOfTheApplications_data()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<bool>("isOne");
        for (const char *key : {"Meta+B", "Alt+B", "Ctrl+Shift+B", "Ctrl+Alt+Delete", "F9", "Shift+F2"}) {
            QTest::newRow(key) << QString::fromLatin1(key) << true;
        }
        for (const char *key : {"", "Meta", "B", "Ctrl+C", "Shift+B", "Space", "Return", "Home"}) {
            QTest::newRow(key) << QString::fromLatin1(key) << false;
        }
    }
    void keyOfTheSessionIsNotOneOfTheApplications()
    {
        QFETCH(const QString, key);
        QTEST(Orla::isForSession(QKeySequence::fromString(key)), "isOne");
    }

    void textFollowsTheRegistry()
    {
        QCOMPARE(m_shortcuts->text(u"close"_s), u"Alt F4"_s);
        QVERIFY(m_shortcuts->assign());
        QCOMPARE(m_shortcuts->text(u"close"_s), u"Meta X"_s);
        QCOMPARE(m_shortcuts->text(u"launch"_s), u"Meta K"_s);
        const ShortcutAction close{.component = u"kwin"_s, .name = u"Window Close"_s};
        m_registry->setKeys(close, {QKeySequence(u"Ctrl+Q"_s)});
        QCOMPARE(m_shortcuts->text(u"close"_s), u"Ctrl Q"_s);
        m_registry->setKeys(close, {});
        QCOMPARE(m_shortcuts->text(u"close"_s), QString());
        QCOMPARE(m_shortcuts->text(u"unknown"_s), QString());
        QCOMPARE(m_shortcuts->text(QString()), QString());
    }

private:
    // With the version that the preferences say, when there is one.
    void reopen(const Orla::DigitRow &digits = Orla::digitRow({}), int version = 0)
    {
        if (version > 0) {
            Orla::AppearanceSettings::openConfig()->group(u"Shortcuts"_s).writeEntry("Version", version);
        }
        auto registry = std::make_unique<FakeRegistry>();
        m_registry = registry.get();
        m_shortcuts = std::make_unique<Shortcuts>(std::move(registry), Orla::AppearanceSettings::openConfig(), digits);
    }

    FakeRegistry *m_registry = nullptr;
    std::unique_ptr<Shortcuts> m_shortcuts;
};

int main(int argc, char **argv)
{
    const QTemporaryDir directory;
    qputenv("XDG_CONFIG_HOME", QFile::encodeName(directory.path()));
    const QGuiApplication application(argc, argv);
    ShortcutsTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_shortcuts.moc"
