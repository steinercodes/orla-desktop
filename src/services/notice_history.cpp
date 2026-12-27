#include "notice_history.h"

#include "notice_json.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QSaveFile>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(historyLog, "orla.notices.history", QtInfoMsg)

namespace Orla
{
namespace
{
constexpr int delay = 1000; // Milliseconds.
constexpr qint64 largestFile = 4LL * 1024 * 1024;
} // namespace

NoticeHistory::NoticeHistory(QString file, QObject *parent) : QObject(parent), m_file(std::move(file))
{
    m_timer.setSingleShot(true);
    m_timer.setInterval(delay);
    connect(&m_timer, &QTimer::timeout, this, &NoticeHistory::finish);
}

NoticeHistory::~NoticeHistory()
{
    if (m_timer.isActive()) {
        finish();
    }
}

QString NoticeHistory::usualFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation) + "/orla/notices.json"_L1;
}

QList<Notice> NoticeHistory::read() const
{
    QFile file(m_file);
    if (m_file.isEmpty() || file.size() > largestFile || !file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return noticesFromJson(QJsonDocument::fromJson(file.readAll())["notices"_L1].toArray(), NoticeParts::Kept);
}

void NoticeHistory::write(const QList<Notice> &notices)
{
    m_waiting = notices;
    if (notices.isEmpty()) {
        finish();
    } else if (!m_timer.isActive()) {
        m_timer.start();
    }
}

void NoticeHistory::finish()
{
    m_timer.stop();
    if (m_file.isEmpty()) {
        return;
    }
    if (m_waiting.isEmpty()) {
        QFile::remove(m_file);
        return;
    }
    const QJsonObject content{{u"version"_s, 1}, {u"notices"_s, noticesToJson(m_waiting, NoticeParts::Kept)}};
    QDir().mkpath(QFileInfo(m_file).path());
    QSaveFile file(m_file);
    // Before anything is in it.
    if (!file.open(QIODevice::WriteOnly) || !file.setPermissions(QFile::ReadOwner | QFile::WriteOwner) ||
        file.write(QJsonDocument(content).toJson(QJsonDocument::Compact)) < 0 || !file.commit()) {
        qCWarning(historyLog) << "The notices were not stored:" << file.errorString();
    }
    m_waiting.clear();
}
} // namespace Orla
