#include "notice_book.h"

#include "activation_token.h"
#include "notice_json.h"
#include "pending_call.h"

#include <QDBusMessage>
#include <QDBusPendingReply>
#include <QJsonDocument>
#include <QJsonObject>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr int answerTime = 1500; // How long a person waits before the shell counts as gone.
constexpr qsizetype largestState = qsizetype(2) * 1024 * 1024; // Characters. All that is kept has less than this.
} // namespace

NoticeBook::NoticeBook(const QDBusConnection &bus, QObject *parent)
    : NoticeSource(parent), m_bus(bus),
      m_watcher(QString::fromLatin1(service), bus, QDBusServiceWatcher::WatchForOwnerChange)
{
    connect(&m_watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &owner) { owner.isEmpty() ? lose() : refresh(); });
    m_bus.connect(QString::fromLatin1(service), QString::fromLatin1(path), QString::fromLatin1(service), u"Changed"_s,
                  this, SLOT(refresh()));
    m_retry.setSingleShot(true);
    m_retry.setInterval(std::chrono::seconds(3));
    connect(&m_retry, &QTimer::timeout, this, &NoticeBook::refresh);
    refresh();
}

QDBusPendingCall NoticeBook::call(const QString &method, const QVariantList &arguments) const
{
    QDBusMessage message = QDBusMessage::createMethodCall(QString::fromLatin1(service), QString::fromLatin1(path),
                                                          QString::fromLatin1(service), method);
    message.setArguments(arguments);
    message.setAutoStartService(false);
    return m_bus.asyncCall(message, answerTime);
}

void NoticeBook::refresh()
{
    if (m_asking) {
        m_askAgain = true;
        return;
    }
    m_asking = true;
    whenAnswered(call(u"List"_s, {}), this, [this](const QDBusPendingCall &answer) {
        m_asking = false;
        const QDBusPendingReply<QString> reply = answer;
        if (reply.isError()) {
            lose();
            // Without a shell there is nothing to ask again: the bus tells when there is one.
            const QString error = reply.error().name();
            if (error != "org.freedesktop.DBus.Error.ServiceUnknown"_L1 &&
                error != "org.freedesktop.DBus.Error.NameHasNoOwner"_L1) {
                m_retry.start();
            }
        } else {
            m_retry.stop();
            take(reply.value());
        }
        if (std::exchange(m_askAgain, false)) {
            refresh();
        }
    });
}

void NoticeBook::take(const QString &state)
{
    const QJsonObject told =
        state.size() > largestState ? QJsonObject() : QJsonDocument::fromJson(state.toUtf8()).object();
    m_all = noticesFromJson(told["notices"_L1].toArray(), NoticeParts::All);
    m_serving = told["serving"_L1].toBool();
    m_available = true;
    m_waiting = false;
    show();
}

// What it had is of no use when nobody can do anything with it, and it may not be true any more.
void NoticeBook::lose()
{
    m_all.clear();
    m_serving = false;
    m_available = false;
    m_waiting = false;
    show();
}

void NoticeBook::show()
{
    QList<NoticeGroup> groups;
    for (const Notice &notice : std::as_const(m_all)) {
        if (!std::ranges::contains(groups, notice.sender, &NoticeGroup::id)) {
            groups.append({.id = notice.sender, .name = notice.name});
        }
    }
    if (!std::ranges::contains(groups, m_chosen, &NoticeGroup::id)) {
        m_chosen.clear();
    }
    QList<Notice> shown = m_all;
    if (!m_chosen.isEmpty()) {
        shown.removeIf([this](const Notice &notice) { return notice.sender != m_chosen; });
    }
    m_groups.setItems(groups);
    m_shown.setItems(shown);
    Q_EMIT changed();
}

int NoticeBook::unread() const
{
    return static_cast<int>(std::ranges::count(m_all, false, &Notice::read));
}

void NoticeBook::setChosen(const QString &chosen)
{
    if (chosen != m_chosen) {
        m_chosen = chosen;
        show();
    }
}

void NoticeBook::ask(const QString &method, const QVariantList &arguments)
{
    whenAnswered(call(method, arguments), this, [this](const QDBusPendingCall &answer) {
        if (answer.isError()) {
            Q_EMIT refused();
        }
    });
}

void NoticeBook::remove(const QString &id)
{
    ask(u"Remove"_s, {id});
}

void NoticeBook::setRead(const QString &id, bool read)
{
    ask(u"SetRead"_s, {id, read});
}

void NoticeBook::readAll()
{
    ask(u"ReadAll"_s, {});
}

void NoticeBook::clear()
{
    ask(u"Clear"_s, {});
}

void NoticeBook::open(const Notice &notice, QWindow *from)
{
    whenActivationToken(from, notice.application, this,
                        [this, id = notice.id](const QString &token) { ask(u"Open"_s, {id, token}); });
}

void NoticeBook::choose(const Notice &notice, const QString &action, QWindow *from)
{
    whenActivationToken(from, notice.application, this, [this, id = notice.id, action](const QString &token) {
        ask(u"Choose"_s, {id, action, token});
    });
}
} // namespace Orla
