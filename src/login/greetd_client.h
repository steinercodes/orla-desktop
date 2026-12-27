#pragma once

#include <QJsonObject>
#include <QLocalSocket>
#include <QObject>

namespace Orla
{
// The words of greetd-ipc(7) through its socket: one answer for each request. greetd talks to PAM and starts the
// session, and this program only carries the questions and the answers.
class GreetdClient : public QObject
{
    Q_OBJECT

public:
    static constexpr quint32 longest = 64 * 1024; // Bytes of a message.

    explicit GreetdClient(QObject *parent = nullptr);

    void open(const QString &socket);
    [[nodiscard]] bool isOpen() const
    {
        return m_socket.state() == QLocalSocket::ConnectedState;
    }
    void send(const QJsonObject &request);

Q_SIGNALS:
    void opened();
    void answered(const QJsonObject &answer);
    // There is nobody there, or it says something that is not of the protocol. Nothing more comes.
    void broken();

private:
    void read();
    void giveUp(const char *why);

    QLocalSocket m_socket;
    QByteArray m_heard;
    bool m_isBroken = false;
};
} // namespace Orla
