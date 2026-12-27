#include "consent_queue.h"

#include <QSignalSpy>
#include <QTest>

using namespace Orla;
using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace
{
struct Answered {
    ConsentAnswer answer;
    QString choice;

    bool operator==(const Answered &) const = default;
};

ConsentQuestion question(const QString &title, ChoiceKinds kinds = {}, const QString &asker = {})
{
    return {.asker = asker, .title = title, .kinds = kinds};
}

Choice application(const QString &id)
{
    return {.id = id, .kind = ChoiceKind::Application, .name = id};
}
} // namespace

class ConsentQueueTest : public QObject
{
    Q_OBJECT

    QList<Answered> m_answers;

    ConsentQueue::Callback record()
    {
        return [this](const ConsentQueue::Reply &reply) { m_answers.append({reply.answer, reply.choice}); };
    }

private Q_SLOTS:
    void init()
    {
        m_answers.clear();
    }

    void showsOneQuestionAtATimeInOrder()
    {
        ConsentQueue queue(0ms);
        QVERIFY(!queue.isActive());
        queue.ask(question(u"first"_s), record());
        queue.ask(question(u"second"_s), record());
        QCOMPARE(queue.title(), u"first"_s);
        queue.reject();
        QCOMPARE(queue.title(), u"second"_s);
        queue.dismiss();
        QVERIFY(!queue.isActive());
        QCOMPARE(m_answers, (QList<Answered>{{ConsentAnswer::Rejected, {}}, {ConsentAnswer::Dismissed, {}}}));
    }

    // A click or key meant for another window must not grant anything to a question that just appeared.
    void ignoresAcceptanceUntilTheQuestionCouldBeRead()
    {
        ConsentQueue queue(50ms);
        queue.ask(question(u"first"_s), record());
        QVERIFY(!queue.isAcceptReady());
        queue.accept();
        QVERIFY(m_answers.isEmpty());
        QTRY_VERIFY(queue.isAcceptReady());
        queue.ask(question(u"second"_s), record());
        queue.accept();
        QCOMPARE(m_answers.size(), 1);
        QVERIFY(!queue.isAcceptReady());
        queue.accept();
        QCOMPARE(m_answers.size(), 1);
    }

    void refusalIsAlwaysImmediate()
    {
        ConsentQueue queue(1h);
        queue.ask(question(u"first"_s), record());
        queue.reject();
        QCOMPARE(m_answers, (QList<Answered>{{ConsentAnswer::Rejected, {}}}));
    }

    void needsAChoiceWhenOneIsAskedFor()
    {
        ConsentQueue queue(0ms);
        queue.ask(question(u"share"_s, ChoiceKind::Monitor), record());
        queue.accept();
        QVERIFY(m_answers.isEmpty());
        queue.accept(u"DP-1"_s);
        QCOMPARE(m_answers, (QList<Answered>{{ConsentAnswer::Accepted, u"DP-1"_s}}));
    }

    void withdrawsShownAndWaitingQuestions()
    {
        ConsentQueue queue(0ms);
        const auto first = queue.ask(question(u"first"_s), record());
        const auto second = queue.ask(question(u"second"_s), record());
        queue.ask(question(u"third"_s), record());
        queue.withdraw(second);
        queue.withdraw(first);
        QCOMPARE(queue.title(), u"third"_s);
        queue.withdraw(first);
        QCOMPARE(m_answers, (QList<Answered>{{ConsentAnswer::Withdrawn, {}}, {ConsentAnswer::Withdrawn, {}}}));
    }

    // Otherwise the next question would be part of the picture being taken.
    void showsNothingWhilePaused()
    {
        ConsentQueue queue(0ms);
        queue.ask(question(u"first"_s), [&](const ConsentQueue::Reply &) { queue.pause(); });
        queue.ask(question(u"second"_s), record());
        queue.accept();
        QVERIFY(!queue.isActive());
        queue.accept();
        queue.ask(question(u"third"_s), record());
        QVERIFY(!queue.isActive());
        queue.resume();
        QCOMPARE(queue.title(), u"second"_s);
        QVERIFY(m_answers.isEmpty());
    }

    // The reply is sent only after the dialog is gone, and a reply may ask something new.
    void isAlreadyClosedWhenTheAnswerArrives()
    {
        ConsentQueue queue(0ms);
        bool wasActive = true;
        queue.ask(question(u"first"_s), [&](const ConsentQueue::Reply &) {
            wasActive = queue.isActive();
            queue.ask(question(u"next"_s), record());
        });
        const QSignalSpy changes(&queue, &ConsentQueue::currentChanged);
        queue.accept();
        QVERIFY(!wasActive);
        QCOMPARE(queue.title(), u"next"_s);
        QCOMPARE(changes.size(), 2);
    }

    void onlyAFewOfTheSameApplicationWait()
    {
        ConsentQueue queue(0ms);
        for (int i = 0; i < 1000; ++i) {
            queue.ask(question(u"first"_s, {}, u"insistent"_s), record());
        }
        queue.ask(question(u"other"_s, {}, u"patient"_s), record());
        QVERIFY(m_answers.isEmpty());
        QTRY_COMPARE(m_answers.size(), 1000 - ConsentQueue::mostOfOne);
        QCOMPARE(m_answers.constFirst().answer, ConsentAnswer::Withdrawn);
        for (int i = 0; i < ConsentQueue::mostOfOne; ++i) {
            QCOMPARE(queue.title(), u"first"_s);
            queue.reject();
        }
        QCOMPARE(queue.title(), u"other"_s);
        // Nor can many of them together do it.
        for (int i = 0; i < 100; ++i) {
            queue.ask(question(u"many"_s, {}, QString::number(i)), record());
        }
        queue.reject();
        int left = 0;
        for (; queue.isActive(); ++left) {
            queue.reject();
        }
        QCOMPARE(left, ConsentQueue::most - 1);
    }

    // They change while the person looks at them, and only what is there can be chosen.
    void applicationsOfAQuestionChange()
    {
        ConsentQueue queue(0ms);
        ConsentQuestion opening = question(u"open"_s, ChoiceKind::Application);
        opening.applications = {application(u"one"_s)};
        const auto id = queue.ask(opening, record());
        ConsentQuestion later = question(u"later"_s, ChoiceKind::Application);
        later.applications = {application(u"three"_s)};
        const auto next = queue.ask(later, record());
        QCOMPARE(queue.applications()->items(), opening.applications);
        queue.setApplications(id, {application(u"two"_s)});
        QCOMPARE(queue.applications()->items(), QList{application(u"two"_s)});
        // Of a question that nobody sees yet.
        queue.setApplications(next, {});
        QCOMPARE(queue.applicationCount(), 1);
        queue.accept(u"one"_s);
        QVERIFY(m_answers.isEmpty());
        queue.accept(u"two"_s);
        QCOMPARE(m_answers, (QList<Answered>{{ConsentAnswer::Accepted, u"two"_s}}));
        QCOMPARE(queue.applicationCount(), 0);
        queue.setApplications(id, {application(u"two"_s)});
        QCOMPARE(queue.applicationCount(), 0);
    }

    // The compositor gives the token of the window, so it has to be there until then.
    void tokenComesBeforeTheEndOfTheQuestion()
    {
        ConsentQueue queue(0ms);
        std::function<void(const QString &)> give;
        int asked = 0;
        queue.setTokenMaker(
            [&](QQuickWindow *, const QString &chosen, const std::function<void(const QString &)> &work) {
                QCOMPARE(chosen, u"one"_s);
                ++asked;
                give = work;
            });
        QStringList tokens;
        const auto ask = [&queue, &tokens] {
            ConsentQuestion opening = question(u"open"_s, ChoiceKind::Application);
            opening.applications = {application(u"one"_s)};
            return queue.ask(opening, [&tokens](const ConsentQueue::Reply &reply) {
                tokens.append(reply.answer == ConsentAnswer::Accepted ? reply.activationToken : u"withdrawn"_s);
            });
        };
        QQuickWindow window;
        ask();
        queue.accept(u"one"_s, &window);
        queue.accept(u"one"_s, &window);
        QCOMPARE(asked, 1);
        QVERIFY(queue.isActive());
        give(u"token"_s);
        QVERIFY(!queue.isActive());
        QCOMPARE(tokens, QStringList{u"token"_s});

        // The application gave up while the compositor was thinking, and another question took its place.
        const auto given = ask();
        queue.accept(u"one"_s, &window);
        queue.withdraw(given);
        ask();
        give(u"late"_s);
        QVERIFY(queue.isActive());
        QCOMPARE(tokens, QStringList({u"token"_s, u"withdrawn"_s}));
    }
};

QTEST_MAIN(ConsentQueueTest)
#include "tst_consent_queue.moc"
