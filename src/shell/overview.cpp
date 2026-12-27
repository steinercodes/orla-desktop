#include "overview.h"

#include "own_bus.h"
#include "shell.h"

#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLoggingCategory>

#include <utility>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

Q_DECLARE_LOGGING_CATEGORY(lcShell)

namespace Orla
{
Overview::Overview(Shell &shell, QObject *parent) : QObject(parent), m_shell(shell)
{
    m_later.setSingleShot(true);
    connect(&m_later, &QTimer::timeout, this, &Overview::send);
    connect(&m_shell, &Shell::turnedToWindow, this, &Overview::hide);
}

Overview *Overview::create(QQmlEngine *engine, QJSEngine *)
{
    auto *shell = engine->singletonInstance<Shell *>("Orla.Shell", "Shell");
    return shell ? new Overview(*shell, engine) : nullptr;
}

void Overview::toggle()
{
    m_requested ? hide() : show();
}

void Overview::show()
{
    if (!m_requested) {
        m_sent.clear();
        setState(true, false);
        m_later.start(0ms);
    }
}

void Overview::hide()
{
    if (m_requested) {
        m_later.stop();
        ask(u"Hide"_s, {m_movement});
        setState(false, false);
    }
}

void Overview::setState(bool requested, bool open)
{
    const bool wasRequested = std::exchange(m_requested, requested);
    const bool wasOpen = std::exchange(m_open, open);
    if (requested != wasRequested) {
        Q_EMIT requestedChanged();
    }
    if (open != wasOpen) {
        Q_EMIT openChanged();
    }
}

void Overview::setPlaces(const QString &output, const QVariantMap &places)
{
    m_places.insert(output, places);
    if (m_requested) {
        m_later.start(0ms);
    }
}

void Overview::send()
{
    QVariantMap all;
    for (const QVariantMap &places : std::as_const(m_places)) {
        all.insert(places);
    }
    const QString text = QString::fromUtf8(
        QJsonDocument(QJsonObject{{"duration"_L1, m_movement}, {"windows"_L1, QJsonObject::fromVariantMap(all)}})
            .toJson(QJsonDocument::Compact));
    if (text == m_sent) {
        return;
    }
    m_sent = text;
    auto *asked = new QDBusPendingCallWatcher(ask(u"Show"_s, {text}), this);
    connect(asked, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *answer) {
        answer->deleteLater();
        if (!m_requested) {
            return;
        }
        if (answer->isError()) {
            qCWarning(lcShell) << "No overview:" << answer->error().message();
            ask(u"Hide"_s, {0}); // One that was only slow would still put the windows away.
            setState(false, false);
            Q_EMIT message(tr("The overview is not available: the compositor did not load its effect"));
        } else {
            setState(true, true);
        }
    });
}

void Overview::drag(const QString &window, const QPointF &middle)
{
    if (m_open) {
        ask(u"Drag"_s, {window, middle.x(), middle.y()});
        m_sent.clear();
    }
}

void Overview::drop(bool leaves)
{
    if (m_open) {
        m_later.start(leaves ? 500ms : 0ms);
    }
}

void Overview::returnKeyboard()
{
    if (!m_requested) {
        m_shell.returnKeyboard();
    }
}

QDBusPendingCall Overview::ask(const QString &method, const QVariantList &arguments)
{
    QDBusMessage call =
        QDBusMessage::createMethodCall(u"org.kde.KWin"_s, u"/org/orla/Overview"_s, u"org.orla.Overview"_s, method);
    call.setArguments(arguments);
    // The compositor only listens to the one that has the name of the shell.
    return ownBus().asyncCall(call, 2000);
}
} // namespace Orla
