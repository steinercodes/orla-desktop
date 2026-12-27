#include "consent_queue.h"

#include <algorithm>
#include <utility>

namespace Orla
{
ConsentQueue::ConsentQueue(std::chrono::milliseconds readingTime, QObject *parent) : QObject(parent)
{
    m_reading.setSingleShot(true);
    m_reading.setInterval(readingTime);
    connect(&m_reading, &QTimer::timeout, this, [this] {
        m_isRead = true;
        Q_EMIT acceptReadyChanged();
    });
}

ConsentQueue::Id ConsentQueue::ask(ConsentQuestion question, Callback callback)
{
    const Id id = ++m_lastId;
    const auto isOfTheSame = [&question](const Entry &entry) { return entry.question.asker == question.asker; };
    if (m_entries.size() >= most || std::ranges::count_if(m_entries, isOfTheSame) >= mostOfOne) {
        QMetaObject::invokeMethod(
            this, [callback = std::move(callback)] { callback({.answer = ConsentAnswer::Withdrawn}); },
            Qt::QueuedConnection);
        return id;
    }
    m_entries.append({.id = id, .question = std::move(question), .callback = std::move(callback)});
    showNext();
    return id;
}

void ConsentQueue::withdraw(Id id)
{
    const auto found = std::ranges::find(m_entries, id, &Entry::id);
    if (found == m_entries.end()) {
        return;
    }
    if (found == m_entries.begin() && m_isShown) {
        finish({.answer = ConsentAnswer::Withdrawn});
    } else {
        const Entry entry = m_entries.takeAt(std::distance(m_entries.begin(), found));
        entry.callback({.answer = ConsentAnswer::Withdrawn});
    }
}

void ConsentQueue::setApplications(Id id, const QList<Choice> &applications)
{
    const auto found = std::ranges::find(m_entries, id, &Entry::id);
    if (found != m_entries.end()) {
        found->question.applications = applications;
        showApplications();
    }
}

void ConsentQueue::showApplications()
{
    m_applications.setItems(current().applications);
    Q_EMIT applicationsChanged();
}

void ConsentQueue::pause()
{
    ++m_pauses;
}

void ConsentQueue::resume()
{
    --m_pauses;
    showNext();
}

void ConsentQueue::accept(const QString &choice, QQuickWindow *window)
{
    const ConsentQuestion question = current();
    if (!isAcceptReady() || (question.kinds && choice.isEmpty())) {
        return;
    }
    if (!question.kinds.testFlag(ChoiceKind::Application)) {
        finish({.answer = ConsentAnswer::Accepted, .choice = choice});
        return;
    }
    if (!std::ranges::contains(question.applications, choice, &Choice::id)) {
        return;
    }
    const auto answer = [this, choice, id = m_entries.constFirst().id](const QString &token) {
        // The application may have given up meanwhile.
        if (m_isShown && m_entries.constFirst().id == id) {
            finish({.answer = ConsentAnswer::Accepted, .choice = choice, .activationToken = token});
        }
    };
    // The compositor only gives one to a window that is still there. A second press does not ask for another.
    m_isRead = false;
    Q_EMIT acceptReadyChanged();
    if (m_makeToken && window) {
        m_makeToken(window, choice, answer);
    } else {
        answer({});
    }
}

void ConsentQueue::reject()
{
    finish({.answer = ConsentAnswer::Rejected});
}

void ConsentQueue::dismiss()
{
    finish({.answer = ConsentAnswer::Dismissed});
}

ConsentQuestion ConsentQueue::current() const
{
    return m_isShown ? m_entries.constFirst().question : ConsentQuestion();
}

void ConsentQueue::showNext()
{
    if (m_isShown || m_pauses > 0 || m_entries.isEmpty()) {
        return;
    }
    m_isShown = true;
    m_isRead = m_reading.intervalAsDuration().count() == 0;
    if (!m_isRead) {
        m_reading.start();
    }
    showApplications();
    Q_EMIT currentChanged();
    Q_EMIT acceptReadyChanged();
}

void ConsentQueue::finish(const Reply &reply)
{
    if (!m_isShown) {
        return;
    }
    const Entry entry = m_entries.takeFirst();
    m_isShown = false;
    m_isRead = false;
    m_reading.stop();
    // The callback decides what follows: it may pause the queue, to take a picture without any question in it.
    pause();
    Q_EMIT currentChanged();
    Q_EMIT acceptReadyChanged();
    showApplications();
    entry.callback(reply);
    resume();
}
} // namespace Orla
