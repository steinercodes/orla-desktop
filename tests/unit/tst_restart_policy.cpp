#include "restart_policy.h"

#include <QTest>

using namespace std::chrono_literals;
using Orla::RestartPolicy;
using Step = Orla::RestartPolicy::Step;

class RestartPolicyTest : public QObject
{
    Q_OBJECT

private slots:
    void rareFailuresOpenAgainAtOnce()
    {
        RestartPolicy policy;
        for (int i = 0; i < 10; ++i) {
            QCOMPARE(policy.failed(2min), Step::Open);
        }
    }

    void repeatedFailuresLeadToTheSafeMode()
    {
        RestartPolicy policy;
        QCOMPARE(policy.failed(10min), Step::Open);
        QCOMPARE(policy.failed(1s), Step::Open);
        QCOMPARE(policy.failed(1s), Step::OpenSafe);
        // It worked for a while, so the normal mode returns.
        QCOMPARE(policy.failed(2min), Step::Open);
    }

    void failuresWithoutEndAskThePerson()
    {
        RestartPolicy policy;
        for (int i = 1; i < RestartPolicy::failuresToAsk; ++i) {
            QVERIFY(policy.failed(200ms) != Step::Ask);
        }
        QCOMPARE(policy.failed(200ms), Step::Ask);
        // Also when what it does after that fails at once.
        QCOMPARE(policy.failed(200ms), Step::Ask);
    }
};

QTEST_APPLESS_MAIN(RestartPolicyTest)
#include "tst_restart_policy.moc"
