#pragma once

#include "item_model.h"

#include <KScreen/Config>

#include <QHash>
#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

#include <functional>

namespace Orla
{
// How the monitors are read and changed. Both answer later, with an empty text or with what went wrong.
struct ScreenAccess {
    std::function<void(QObject *context, std::function<void(const KScreen::ConfigPtr &config, const QString &error)>)>
        read;
    std::function<void(QObject *context, const KScreen::ConfigPtr &config, std::function<void(const QString &error)>)>
        write;

    static ScreenAccess ofCompositor();
};

// A monitor whose brightness the compositor can change.
struct ScreenLight {
    Q_GADGET
    QML_VALUE_TYPE(screenLight)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(int percent MEMBER percent)

public:
    QString id{}; // The name of its connector, as Qt also calls it.
    QString name{};
    int percent = 100;

    bool operator==(const ScreenLight &) const = default;
};

class ScreenLights : public ItemModel<ScreenLight>
{
    Q_OBJECT

public:
    using ItemModel::ItemModel;
};

// The brightness of each monitor, which KWin changes in the monitor itself, or in the picture when that cannot.
class Brightness : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Only those that can change it. In a window of another desktop there is none.
    Q_PROPERTY(QAbstractItemModel *screens READ screens CONSTANT)
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(QList<Orla::ScreenLight> lights READ lights NOTIFY changed)
    Q_PROPERTY(int least READ lowest CONSTANT)

public:
    // As in the prototype, so that nobody loses the picture.
    static constexpr int least = 20;

    explicit Brightness(QObject *parent = nullptr, ScreenAccess access = ScreenAccess::ofCompositor());

    [[nodiscard]] QAbstractItemModel *screens()
    {
        return &m_screens;
    }
    [[nodiscard]] int count() const
    {
        return m_screens.rowCount();
    }
    [[nodiscard]] static int lowest()
    {
        return least;
    }
    [[nodiscard]] QList<ScreenLight> lights() const
    {
        return m_screens.items();
    }
    // Of this monitor, or -1 when it cannot change.
    Q_INVOKABLE [[nodiscard]] int of(const QString &screen) const;
    // The given one, or the first that can, or empty.
    Q_INVOKABLE [[nodiscard]] QString nearest(const QString &screen) const;
    Q_INVOKABLE void set(const QString &screen, int percent);

Q_SIGNALS:
    void changed();

private:
    void take(const KScreen::ConfigPtr &config);
    void show();
    void send();

    ScreenAccess m_access;
    ScreenLights m_screens;
    KScreen::ConfigPtr m_config;
    QHash<QString, int> m_wanted; // What was asked and is not in the compositor yet.
    bool m_sending = false;
};
} // namespace Orla
