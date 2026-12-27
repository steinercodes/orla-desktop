#pragma once

#include "item_model.h"
#include "object_tree.h"
#include "wifi_network.h"

#include <QDBusContext>
#include <QHash>
#include <QTimer>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// The wireless networks and the cable, as NetworkManager has them. A password never comes here: NetworkManager asks for
// it, and NetworkSecrets answers.
class Network : public QObject, protected QDBusContext
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool available READ isAvailable NOTIFY changed)
    // The computer has what each one needs.
    Q_PROPERTY(bool hasWifi READ hasWifi NOTIFY changed)
    Q_PROPERTY(bool hasCable READ hasCable NOTIFY changed)
    Q_PROPERTY(bool enabled READ isEnabled WRITE setEnabled NOTIFY changed)
    // By a key or a switch of the computer, which no program can change.
    Q_PROPERTY(bool blocked READ isBlocked NOTIFY changed)
    Q_PROPERTY(bool scanning READ isScanning NOTIFY changed)
    // The network in use, or the one that is being joined. Its id is empty when there is none.
    Q_PROPERTY(Orla::WifiNetwork current READ current NOTIFY changed)
    Q_PROPERTY(bool needsEntry READ needsEntry NOTIFY changed)
    Q_PROPERTY(QString entryAddress READ entryAddress NOTIFY changed)
    Q_PROPERTY(QAbstractListModel *networks READ networks CONSTANT)
    // The same ones, for a list that JavaScript makes.
    Q_PROPERTY(QList<Orla::WifiNetwork> networkList READ networkList NOTIFY changed)
    // "", "unplugged", "connecting" or "connected".
    Q_PROPERTY(QString cable READ cable NOTIFY changed)
    Q_PROPERTY(int cableRate READ cableRate NOTIFY changed)
    Q_PROPERTY(QString cableAddress READ cableAddress NOTIFY changed)

public:
    explicit Network(const QDBusConnection &bus = QDBusConnection::systemBus(), QObject *parent = nullptr);
    static Network *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isAvailable() const
    {
        return m_tree.isAvailable();
    }
    [[nodiscard]] bool hasWifi() const
    {
        return !m_wifi.isEmpty();
    }
    [[nodiscard]] bool hasCable() const
    {
        return !m_wired.isEmpty();
    }
    [[nodiscard]] bool isEnabled() const;
    void setEnabled(bool enabled);
    [[nodiscard]] bool isBlocked() const;
    [[nodiscard]] bool isScanning() const
    {
        return m_scan.isActive();
    }
    // Whether everything can be reached, and whether the network wants the person to enter on a page first.
    [[nodiscard]] bool isOnline() const;
    [[nodiscard]] bool needsEntry() const;
    // A page of the web that such a network answers with its own. Empty when the service does not look for it.
    [[nodiscard]] QString entryAddress() const;
    [[nodiscard]] WifiNetwork current() const;
    [[nodiscard]] ItemModel<WifiNetwork> *networks()
    {
        return &m_networks;
    }
    [[nodiscard]] QList<WifiNetwork> networkList() const
    {
        return m_networks.items();
    }
    [[nodiscard]] QString cable() const;
    [[nodiscard]] int cableRate() const;
    [[nodiscard]] QString cableAddress() const;

    // An empty value when there is none.
    Q_INVOKABLE Orla::WifiNetwork network(const QString &id) const;

    Q_INVOKABLE void join(const QString &id);
    // One that does not say its name.
    Q_INVOKABLE void joinHidden(const QString &name);
    Q_INVOKABLE void leave();
    Q_INVOKABLE void forget(const QString &id);
    Q_INVOKABLE void scan();

    // Of a network that is saved.
    Q_INVOKABLE void setAutomatic(const QString &id, bool automatic);
    Q_INVOKABLE void setLimited(const QString &id, bool limited);
    Q_INVOKABLE void setPrivateAddress(const QString &id, bool isPrivate);
    Q_INVOKABLE void setNameServer(const QString &id, const QString &server);

Q_SIGNALS:
    void changed();
    // What this object was asked for. The reason is "away", "address", "permission" or "other". When the person did not
    // give the password there is nothing to say.
    void joined(const QString &name);
    void failed(const QString &name, const QString &reason);

private Q_SLOTS:
    void connectionUpdated();
    void deviceStateChanged(uint state, uint previous, uint reason);

private:
    struct Attempt {
        QString id{};
        QString name{};
        QString connection{}; // Only when it was made for this. It goes away if this fails.
        int number = 0;       // Of all of them, to know the answers that come late.
        bool running = false;
        bool begun = false; // The device works on it, and not any more on the network of before.
    };

    void read();
    void readDevices();
    void readSaved();
    [[nodiscard]] QList<WifiNetwork> list() const;
    void describeSaved(const InterfaceMap &settings, WifiNetwork &network) const;
    void describeCurrent(WifiNetwork &network) const;
    [[nodiscard]] QString savedPath(const QString &id) const;
    [[nodiscard]] QString accessPoint(const QString &id) const;
    [[nodiscard]] QString address(const QString &device, QString *gateway = nullptr) const;
    [[nodiscard]] QString active() const;
    void add(const QString &id, bool hidden);
    void begin(const QString &id, const QString &name);
    [[nodiscard]] bool isOnAttempt() const;
    void fail(const QString &reason);
    void change(const QString &id, const std::function<void(InterfaceMap &)> &edit);
    void finishScan();

    QDBusConnection m_bus;
    ObjectTree m_tree;
    QString m_wifi;
    QString m_wired;
    QHash<QString, InterfaceMap> m_saved; // By the path of the connection. Empty while its answer did not come.
    ItemModel<WifiNetwork> m_networks;
    Attempt m_attempt;
    int m_attempts = 0;
    QTimer m_scan; // How long to wait for it to finish.
    qint64 m_lastScan = 0;
    QByteArray m_wanted; // The hidden network that the scan looks for.
};
} // namespace Orla
