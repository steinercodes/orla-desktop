#include "desktop_list.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr int answerTime = 1500; // How long a person waits before the shell counts as gone.
const QString service = u"org.orla.Shell"_s;
const QString path = u"/org/orla/Shell"_s;

QDBusPendingCall call(const QString &method, const QVariantList &arguments)
{
    QDBusMessage message = QDBusMessage::createMethodCall(service, path, service, method);
    message.setArguments(arguments);
    message.setAutoStartService(false);
    return QDBusConnection::sessionBus().asyncCall(message, answerTime);
}
} // namespace

DesktopList::DesktopList(QObject *parent)
    : QObject(parent), m_watcher(service, QDBusConnection::sessionBus(), QDBusServiceWatcher::WatchForOwnerChange)
{
    connect(&m_watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &DesktopList::refresh);
    QDBusConnection::sessionBus().connect(service, path, service, u"StateChanged"_s, this, SLOT(refresh()));
    m_retry.setSingleShot(true);
    m_retry.setInterval(std::chrono::seconds(3));
    connect(&m_retry, &QTimer::timeout, this, &DesktopList::refresh);
    refresh();
}

void DesktopList::refresh()
{
    if (m_asking) {
        m_askAgain = true;
        return;
    }
    m_asking = true;
    connect(new QDBusPendingCallWatcher(call(u"State"_s, {}), this), &QDBusPendingCallWatcher::finished, this,
            &DesktopList::answered);
}

void DesktopList::answered(QDBusPendingCallWatcher *watcher)
{
    const QDBusPendingReply<QString> reply = *watcher;
    watcher->deleteLater();
    m_asking = false;
    if (reply.isError()) {
        setAvailable(false);
        m_retry.start();
    } else {
        m_retry.stop();
        take(reply.value());
    }
    if (std::exchange(m_askAgain, false)) {
        refresh();
    }
}

void DesktopList::take(const QString &state)
{
    const QJsonObject told = QJsonDocument::fromJson(state.toUtf8()).object();
    const QVariantList list = told["desktops"_L1].toArray().toVariantList();
    const bool arranges = told["arranges"_L1].toBool();
    if (list != m_list || arranges != m_arranges || !m_available) {
        m_list = list;
        m_arranges = arranges;
        m_available = true;
        Q_EMIT changed();
    }
}

void DesktopList::setAvailable(bool available)
{
    if (available != m_available) {
        m_available = available;
        Q_EMIT changed();
    }
}

void DesktopList::ask(const QString &method, const QVariantList &arguments)
{
    auto *watcher = new QDBusPendingCallWatcher(call(method, arguments), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        if (watcher->isError()) {
            setAvailable(false);
            m_retry.start();
            Q_EMIT refused();
        }
    });
}

void DesktopList::add()
{
    ask(u"AddDesktop"_s, {});
}

void DesktopList::rename(const QString &id, const QString &name)
{
    ask(u"RenameDesktop"_s, {id, name});
}

void DesktopList::move(const QString &id, int step)
{
    ask(u"MoveDesktop"_s, {id, step});
}

void DesktopList::remove(const QString &id)
{
    ask(u"RemoveDesktop"_s, {id});
}

void DesktopList::arrange(const QString &kind)
{
    ask(u"ArrangeWindows"_s, {kind});
}

void DesktopList::showOverview()
{
    ask(u"ToggleOverview"_s, {});
}

void DesktopList::leaveSession()
{
    ask(u"Leave"_s, {});
}
} // namespace Orla
