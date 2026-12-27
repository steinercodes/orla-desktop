#pragma once

#include "bluetooth_device.h"
#include "item_model.h"
#include "object_tree.h"

#include <QHash>
#include <QSet>
#include <QTimer>

#include <functional>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// The Bluetooth devices, as BlueZ has them. The questions of pairing are of PairingQuestions.
class Bluetooth : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // The service is there, and the computer has what it needs.
    Q_PROPERTY(bool available READ isAvailable NOTIFY changed)
    // Turned off below BlueZ, by another desktop or by a key. To turn it on undoes that when it can.
    Q_PROPERTY(bool blocked READ isBlocked NOTIFY changed)
    Q_PROPERTY(bool enabled READ isEnabled WRITE setEnabled NOTIFY changed)
    // Other devices can find this computer.
    Q_PROPERTY(bool visible READ isVisible WRITE setVisible NOTIFY changed)
    Q_PROPERTY(QString name READ name NOTIFY changed)
    Q_PROPERTY(bool searching READ isSearching NOTIFY changed)
    // Those that are paired and then those that the search found.
    Q_PROPERTY(QAbstractListModel *devices READ devices CONSTANT)
    // The same ones, for a list that JavaScript makes.
    Q_PROPERTY(QList<Orla::BluetoothDevice> deviceList READ deviceList NOTIFY changed)
    Q_PROPERTY(int connectedCount READ connectedCount NOTIFY changed)
    // The first of them.
    Q_PROPERTY(Orla::BluetoothDevice connected READ connected NOTIFY changed)

public:
    // "unblock" is unblockBluetooth(), or something else in a test.
    explicit Bluetooth(const QDBusConnection &bus = QDBusConnection::systemBus(), QObject *parent = nullptr,
                       std::function<bool()> unblock = {});
    static Bluetooth *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isAvailable() const
    {
        return !m_adapter.isEmpty();
    }
    [[nodiscard]] bool isBlocked() const;
    [[nodiscard]] bool isEnabled() const;
    void setEnabled(bool enabled);
    [[nodiscard]] bool isVisible() const;
    void setVisible(bool visible);
    [[nodiscard]] QString name() const;
    [[nodiscard]] bool isSearching() const
    {
        return m_search.isActive();
    }
    [[nodiscard]] ItemModel<BluetoothDevice> *devices()
    {
        return &m_devices;
    }
    [[nodiscard]] QList<BluetoothDevice> deviceList() const
    {
        return m_devices.items();
    }
    [[nodiscard]] int connectedCount() const;
    [[nodiscard]] BluetoothDevice connected() const;

    // An empty value when there is none.
    Q_INVOKABLE Orla::BluetoothDevice device(const QString &id) const;

    // It ends by itself after a while.
    Q_INVOKABLE void search();
    Q_INVOKABLE void stopSearch();
    // Pairs first with one that is not saved.
    Q_INVOKABLE void connectTo(const QString &id);
    Q_INVOKABLE void disconnectFrom(const QString &id);
    Q_INVOKABLE void forget(const QString &id);
    Q_INVOKABLE void rename(const QString &id, const QString &name);

Q_SIGNALS:
    void changed();
    // What this object was asked for. The reason is "away", "refused", "blocked" or "other". The name is empty when it
    // is about Bluetooth itself.
    void joined(const QString &name);
    void left(const QString &name);
    void failed(const QString &name, const QString &reason);

private:
    void read();
    [[nodiscard]] QList<BluetoothDevice> list();
    void link(const QString &id);
    void fail(const QString &id, const QDBusError &error);
    void setAdapter(const QString &property, const QVariant &value);

    ObjectTree m_tree;
    QString m_adapter;
    ItemModel<BluetoothDevice> m_devices;
    QHash<QString, QString> m_steps; // By device.
    QSet<QString> m_found;           // They were near while Orla searched.
    QTimer m_search;
    std::function<bool()> m_unblock;
    bool m_waitsForUnblock = false;
};
} // namespace Orla
