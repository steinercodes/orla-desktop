#include "greetd_client.h"

#include <QJsonDocument>
#include <QLoggingCategory>

#include <cstring>

Q_LOGGING_CATEGORY(lcGreetd, "orla.greetd")

namespace Orla
{
GreetdClient::GreetdClient(QObject *parent) : QObject(parent)
{
    connect(&m_socket, &QLocalSocket::connected, this, &GreetdClient::opened);
    connect(&m_socket, &QLocalSocket::readyRead, this, &GreetdClient::read);
    connect(&m_socket, &QLocalSocket::disconnected, this, [this] { giveUp("greetd is gone"); });
    connect(&m_socket, &QLocalSocket::errorOccurred, this, [this] { giveUp("greetd does not answer"); });
}

void GreetdClient::open(const QString &socket)
{
    if (socket.isEmpty()) {
        giveUp("greetd did not start this program");
        return;
    }
    m_socket.connectToServer(socket);
}

void GreetdClient::send(const QJsonObject &request)
{
    QByteArray text = QJsonDocument(request).toJson(QJsonDocument::Compact);
    const auto size = static_cast<quint32>(text.size());
    QByteArray head(sizeof(size), Qt::Uninitialized);
    std::memcpy(head.data(), &size, sizeof(size)); // In the order of this computer.
    m_socket.write(head);
    m_socket.write(text);
    text.fill('\0');
}

void GreetdClient::read()
{
    m_heard += m_socket.readAll();
    quint32 size = 0;
    while (!m_isBroken && m_heard.size() >= qsizetype{sizeof(size)}) {
        std::memcpy(&size, m_heard.constData(), sizeof(size));
        if (size > longest) {
            giveUp("A message is too long");
            return;
        }
        const qsizetype whole = qsizetype{sizeof(size)} + size;
        if (m_heard.size() < whole) {
            return;
        }
        const QJsonDocument message = QJsonDocument::fromJson(m_heard.sliced(sizeof(size), size));
        m_heard.remove(0, whole);
        if (!message.isObject()) {
            giveUp("A message is not an object");
            return;
        }
        Q_EMIT answered(message.object());
    }
}

void GreetdClient::giveUp(const char *why)
{
    if (std::exchange(m_isBroken, true)) {
        return;
    }
    qCWarning(lcGreetd) << why;
    m_socket.abort();
    Q_EMIT broken();
}
} // namespace Orla
