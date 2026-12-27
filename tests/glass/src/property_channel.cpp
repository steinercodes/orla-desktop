#include "property_channel.h"

#include <QColor>
#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QUrl>
#include <QVariant>

#include <array>
#include <cstdio>
#include <unistd.h>

using namespace Qt::StringLiterals;

namespace orla::proof {

PropertyChannel::PropertyChannel(QObject &target, QObject *parent)
    : QObject(parent)
    , m_target(target)
    , m_notifier(STDIN_FILENO, QSocketNotifier::Read)
{
    if (!m_output.open(stdout, QIODevice::WriteOnly)) {
        qFatal("Could not open stdout");
    }
    connect(&m_notifier, &QSocketNotifier::activated, this, &PropertyChannel::readAvailable);
}

void PropertyChannel::readAvailable()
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
        const QByteArray line = m_pending.first(end).trimmed();
        m_pending.remove(0, end + 1);
        m_output.write(execute(line) + '\n');
        m_output.flush();
    }
}

QByteArray PropertyChannel::execute(const QByteArray &line)
{
    const qsizetype nameStart = line.indexOf(' ') + 1;
    const qsizetype nameEnd = line.indexOf(' ', nameStart);
    const QByteArray name = line.sliced(nameStart, (nameEnd < 0 ? line.size() : nameEnd) - nameStart);
    if (line.startsWith("set ") && nameEnd > 0) {
        const QJsonArray value = QJsonDocument::fromJson('[' + line.sliced(nameEnd + 1) + ']').array();
        if (value.size() != 1 || !m_target.setProperty(name.constData(), value.first().toVariant())) {
            return "[]";
        }
    }
    const QVariant value = m_target.property(name.constData());
    if (!value.isValid()) {
        return "[]";
    }
    const QJsonValue json = value.metaType() == QMetaType::fromType<QColor>()
        ? QJsonValue(value.value<QColor>().name(QColor::HexArgb))
        : QJsonValue::fromVariant(value);
    return QJsonDocument(QJsonArray{json}).toJson(QJsonDocument::Compact);
}

} // namespace orla::proof
