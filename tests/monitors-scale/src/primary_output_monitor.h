#pragma once

#include <QObject>
#include <QSharedPointer>
#include <QString>

namespace KScreen {
class Config;
}

namespace orla::proof {

// Follows the primary output of the session, which plain Wayland does not tell.
class PrimaryOutputMonitor : public QObject
{
    Q_OBJECT

public:
    explicit PrimaryOutputMonitor(QObject *parent = nullptr);

Q_SIGNALS:
    void primaryChanged(const QString &name);
    void unavailable(const QString &reason);

private:
    void update();

    QSharedPointer<KScreen::Config> m_config;
};

} // namespace orla::proof
