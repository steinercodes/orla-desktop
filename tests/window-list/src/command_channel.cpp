#include "command_channel.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <array>
#include <cstdio>
#include <unistd.h>

using namespace Qt::StringLiterals;

namespace orla::proof {

CommandChannel::CommandChannel(WindowListModel &model, QObject *parent)
    : QObject(parent)
    , m_model(model)
    , m_notifier(STDIN_FILENO, QSocketNotifier::Read)
{
    if (!m_output.open(stdout, QIODevice::WriteOnly)) {
        qFatal("Could not open stdout");
    }
    connect(&m_notifier, &QSocketNotifier::activated, this, &CommandChannel::readAvailable);
}

void CommandChannel::readAvailable()
{
    std::array<char, 4096> buffer{};
    const ssize_t count = ::read(STDIN_FILENO, buffer.data(), buffer.size());
    if (count <= 0) {
        m_notifier.setEnabled(false);
        QCoreApplication::quit();
        return;
    }
    m_pending.append(buffer.data(), count);
    for (qsizetype end = m_pending.indexOf('\n'); end >= 0; end = m_pending.indexOf('\n')) {
        const QString line = QString::fromUtf8(m_pending.first(end)).trimmed();
        m_pending.remove(0, end + 1);
        m_output.write(execute(line) + '\n');
        m_output.flush();
    }
}

QByteArray CommandChannel::execute(const QString &line)
{
    const QStringList words = line.split(u' ', Qt::SkipEmptyParts);
    const QString command = words.value(0);
    const QString id = words.value(1);

    QJsonObject reply;
    if (command == "list"_L1) {
        const QHash<int, QByteArray> roles = m_model.roleNames();
        QJsonArray windows;
        for (int row = 0; row < m_model.rowCount(); ++row) {
            QJsonObject window;
            for (auto role = roles.begin(); role != roles.end(); ++role) {
                window.insert(QString::fromUtf8(role.value()),
                              QJsonValue::fromVariant(m_model.data(m_model.index(row), role.key())));
            }
            windows.append(window);
        }
        reply.insert(u"windows"_s, windows);
    } else if (command == "activate"_L1) {
        reply.insert(u"ok"_s, m_model.activate(id));
    } else if (command == "minimize"_L1 || command == "restore"_L1) {
        reply.insert(u"ok"_s, m_model.setMinimized(id, command == "minimize"_L1));
    } else if (command == "close"_L1) {
        reply.insert(u"ok"_s, m_model.close(id));
    } else if (command == "move"_L1) {
        reply.insert(u"ok"_s, m_model.moveToDesktop(id, words.value(2)));
    } else {
        reply.insert(u"error"_s, u"unknown command"_s);
    }
    return QJsonDocument(reply).toJson(QJsonDocument::Compact);
}

} // namespace orla::proof
