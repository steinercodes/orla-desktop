#pragma once

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

#include <memory>

namespace orla::proof {

// Whether the compositor can blur right now. KWindowEffects knows this but does not announce changes,
// so this listens to ext-background-effect-v1 directly. It never creates per-surface objects.
class BlurCapability : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool available READ isAvailable NOTIFY availableChanged)

public:
    explicit BlurCapability(QObject *parent = nullptr);
    ~BlurCapability() override;

    [[nodiscard]] bool isAvailable() const;

Q_SIGNALS:
    void availableChanged();

private:
    class Manager;

    void setAvailable(bool available);

    std::unique_ptr<Manager> m_manager;
    bool m_available = false;
};

} // namespace orla::proof
