#pragma once

#include <QObject>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

#include <thread>

namespace Orla
{
// How much some files and folders take, measured away from the interface. The number grows meanwhile.
class FolderSize : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QList<QUrl> files READ files WRITE setFiles NOTIFY filesChanged)
    Q_PROPERTY(qint64 bytes READ bytes NOTIFY changed)
    Q_PROPERTY(bool measuring READ isMeasuring NOTIFY changed)

public:
    using QObject::QObject;

    [[nodiscard]] QList<QUrl> files() const
    {
        return m_files;
    }
    void setFiles(const QList<QUrl> &files);
    [[nodiscard]] qint64 bytes() const
    {
        return m_bytes;
    }
    [[nodiscard]] bool isMeasuring() const
    {
        return m_isMeasuring;
    }
    Q_INVOKABLE void measure();

Q_SIGNALS:
    void filesChanged();
    void changed();

private:
    QList<QUrl> m_files;
    qint64 m_bytes = 0;
    bool m_isMeasuring = false;
    int m_round = 0;
    std::jthread m_work;
};
} // namespace Orla
