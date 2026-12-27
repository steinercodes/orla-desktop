#pragma once

#include "item_model.h"
#include "notice.h"
#include "notice_source.h"

#include <QDBusConnection>
#include <QDBusServiceWatcher>
#include <QTimer>
#include <QWindow>

namespace Orla
{
// One of those that sent the notices.
struct NoticeGroup {
    Q_GADGET
    QML_VALUE_TYPE(noticeGroup)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString name MEMBER name)

public:
    QString id{}; // Notice::sender.
    QString name{};

    bool operator==(const NoticeGroup &) const = default;
};

// The notices of the session for another program of Orla: the shell has them, and does what a person does with them
// (src/shell/notice_commands.h).
class NoticeBook : public NoticeSource
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Whether the shell answers.
    Q_PROPERTY(bool available READ isAvailable NOTIFY changed)
    // Until it is known if there are any.
    Q_PROPERTY(bool waiting READ isWaiting NOTIFY changed)
    // Who sent them, from the one of the newest.
    Q_PROPERTY(QAbstractItemModel *groups READ groups CONSTANT)
    Q_PROPERTY(int groupCount READ groupCount NOTIFY changed)
    // Shows only those of this one. Empty for all of them, as when its last one leaves.
    Q_PROPERTY(QString chosen READ chosen WRITE setChosen NOTIFY changed)

public:
    static constexpr auto service = "org.orla.Shell.Notices"; // Also the name of its interface.
    static constexpr auto path = "/org/orla/Shell/Notices";

    explicit NoticeBook(QObject *parent = nullptr) : NoticeBook(QDBusConnection::sessionBus(), parent) {}
    explicit NoticeBook(const QDBusConnection &bus, QObject *parent = nullptr);

    [[nodiscard]] ItemModel<Notice> *all() override
    {
        return &m_shown;
    }
    [[nodiscard]] int count() const override
    {
        return static_cast<int>(m_all.size());
    }
    [[nodiscard]] int unread() const override;
    [[nodiscard]] bool isServing() const override
    {
        return m_serving;
    }
    [[nodiscard]] bool isAvailable() const
    {
        return m_available;
    }
    [[nodiscard]] bool isWaiting() const
    {
        return m_waiting;
    }
    [[nodiscard]] ItemModel<NoticeGroup> *groups()
    {
        return &m_groups;
    }
    [[nodiscard]] int groupCount() const
    {
        return m_groups.rowCount();
    }
    [[nodiscard]] QString chosen() const
    {
        return m_chosen;
    }
    void setChosen(const QString &chosen);

    void remove(const QString &id) override;
    void setRead(const QString &id, bool read) override;
    void readAll() override;
    void clear() override;
    // What comes to the front can take the focus from this window, where the person asked.
    Q_INVOKABLE void open(const Orla::Notice &notice, QWindow *from);
    Q_INVOKABLE void choose(const Orla::Notice &notice, const QString &action, QWindow *from);

Q_SIGNALS:
    // The shell did not answer to what the person asked.
    void refused();

private Q_SLOTS:
    void refresh();

private:
    [[nodiscard]] QDBusPendingCall call(const QString &method, const QVariantList &arguments) const;
    void ask(const QString &method, const QVariantList &arguments);
    void take(const QString &state);
    void show();
    void lose();

    QDBusConnection m_bus;
    QDBusServiceWatcher m_watcher;
    QTimer m_retry;
    QList<Notice> m_all;
    ItemModel<Notice> m_shown;
    ItemModel<NoticeGroup> m_groups;
    QString m_chosen;
    bool m_serving = false;
    bool m_available = false;
    bool m_waiting = true;
    bool m_asking = false;
    bool m_askAgain = false;
};
} // namespace Orla
