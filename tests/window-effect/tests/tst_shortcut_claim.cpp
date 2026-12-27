#include "shortcut_claim.h"

#include <QAction>
#include <QTest>

using namespace Qt::StringLiterals;
using orla::proof::ClaimStatus;

namespace {

class FakeRegistry : public orla::proof::ShortcutRegistry
{
public:
    bool isAvailable() const override { return available; }
    QStringList owners(const QKeySequence &) const override { return currentOwners; }
    bool bind(QAction &, const QKeySequence &) override
    {
        ++bindCalls;
        return accepts;
    }

    bool available = true;
    bool accepts = true;
    QStringList currentOwners;
    int bindCalls = 0;
};

} // namespace

class TestShortcutClaim : public QObject
{
    Q_OBJECT

private slots:
    void registersFreeShortcut()
    {
        const auto claim = orla::proof::claimShortcut(registry, action, QKeySequence(u"Meta+K"_s));
        QCOMPARE(claim.status, ClaimStatus::Registered);
        QCOMPARE(registry.bindCalls, 1);
    }

    void neverBindsShortcutOfAnotherProgram()
    {
        registry.currentOwners = {u"kwin: Edit Tiles"_s};
        const auto claim = orla::proof::claimShortcut(registry, action, QKeySequence(u"Meta+T"_s));
        QCOMPARE(claim.status, ClaimStatus::Taken);
        QCOMPARE(claim.owners, registry.currentOwners);
        QCOMPARE(registry.bindCalls, 0);
    }

    // Another program can take the shortcut between the check and the registration.
    void reportsShortcutLostWhileRegistering()
    {
        registry.accepts = false;
        const auto claim = orla::proof::claimShortcut(registry, action, QKeySequence(u"Meta+K"_s));
        QCOMPARE(claim.status, ClaimStatus::Taken);
    }

    void reportsMissingService()
    {
        registry.available = false;
        const auto claim = orla::proof::claimShortcut(registry, action, QKeySequence(u"Meta+K"_s));
        QCOMPARE(claim.status, ClaimStatus::Unavailable);
        QCOMPARE(registry.bindCalls, 0);
    }

    void rejectsInvalidSequence_data()
    {
        QTest::addColumn<QString>("text");
        QTest::newRow("empty") << QString();
        QTest::newRow("unknown key") << u"Meta+Nonsense"_s;
    }

    void rejectsInvalidSequence()
    {
        QFETCH(const QString, text);
        const auto claim = orla::proof::claimShortcut(registry, action, QKeySequence(text));
        QCOMPARE(claim.status, ClaimStatus::Invalid);
        QCOMPARE(registry.bindCalls, 0);
    }

    void init() { registry = {}; }

private:
    FakeRegistry registry;
    QAction action;
};

QTEST_MAIN(TestShortcutClaim)
#include "tst_shortcut_claim.moc"
