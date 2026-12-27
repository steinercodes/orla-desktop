#pragma once

#include "item_model.h"
#include "notice.h"
#include "notice_history.h"
#include "notice_preferences.h"
#include "notice_source.h"

#include <QDBusConnection>
#include <QDBusContext>
#include <QDateTime>
#include <QElapsedTimer>
#include <QHash>
#include <QImage>
#include <QTimer>
#include <QVariantMap>

#include <functional>

class QDBusServiceWatcher;

namespace Orla
{
// Who sent a notice, as far as Orla can tell.
struct NoticeSender {
    QString application{}; // The id of its desktop entry, or empty.
    QString name{};
    QString icon{}; // Of the application, for Notice::icon.
    bool ownIcon = false;
};

// What the programs tell the person: the server of the freedesktop standard, for one program of the session. It keeps
// the last ones, and says which are on the screen now.
class Notices : public NoticeSource, protected QDBusContext
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // On the screen, from top to bottom: the newest at the end.
    Q_PROPERTY(QAbstractItemModel *cards READ cards CONSTANT)
    Q_PROPERTY(int cardCount READ cardCount NOTIFY changed)
    // No card leaves meanwhile, because the person is at one of them.
    Q_PROPERTY(bool held READ isHeld WRITE setHeld NOTIFY heldChanged)

public:
    static constexpr int mostCards = 3;
    static constexpr int mostCardsInASecond = 10;
    static constexpr int cardTime = 6500; // Milliseconds, of notify() in design/orla-core.js.

    using Identify = std::function<NoticeSender(const QString &entry, const QString &name)>;

    // Without a file nothing is kept for the next session.
    Notices(const QDBusConnection &bus, NoticePreferences *preferences, const QString &file, QObject *parent = nullptr);
    ~Notices() override;
    static Notices *create(QQmlEngine *engine, QJSEngine *);

    // How to know the application of a sender. Without it, the program is believed. Also for what is already there: an
    // application may have left, or have another icon, since the last session.
    void setIdentify(Identify identify);

    [[nodiscard]] ItemModel<Notice> *all() override
    {
        return &m_all;
    }
    [[nodiscard]] ItemModel<Notice> *cards()
    {
        return &m_cards;
    }
    [[nodiscard]] int count() const override
    {
        return m_all.rowCount();
    }
    [[nodiscard]] int cardCount() const
    {
        return m_cards.rowCount();
    }
    [[nodiscard]] int unread() const override;
    // Those that the person did not read, the newest first.
    Q_INVOKABLE [[nodiscard]] QList<Orla::Notice> latest(int amount) const;
    // Empty when it is not there any more.
    Q_INVOKABLE [[nodiscard]] Orla::Notice named(const QString &id) const;
    [[nodiscard]] bool isServing() const override
    {
        return m_serving;
    }
    [[nodiscard]] bool isHeld() const
    {
        return m_held.isValid();
    }
    void setHeld(bool held);
    [[nodiscard]] QImage picture(const QString &id) const
    {
        return m_pictures.value(id);
    }

    // From Orla itself. "name" is what the notice is about, so that a new one takes the place of the one before.
    // The answer to its buttons is of whoever told it. The application is the one that it is about,
    // and then it is its sender: the person may silence it.
    Q_INVOKABLE void tell(const QString &name, const QString &title, const QString &body,
                          const QString &application = {}, bool urgent = false,
                          const QList<Orla::NoticeAction> &actions = {});

    // The person turned to it. True when its program knows what to do then; otherwise its application can be opened.
    // The token lets a window of it take the focus.
    Q_INVOKABLE bool open(const QString &id, const QString &activationToken = {});
    // One of its buttons.
    Q_INVOKABLE void choose(const QString &id, const QString &action, const QString &activationToken = {});
    // From the screen, not from the list.
    Q_INVOKABLE void dismiss(const QString &id);
    void remove(const QString &id) override;
    void setRead(const QString &id, bool read) override;
    void readAll() override;
    void clear() override;

    // The standard.
    [[nodiscard]] uint receive(const QString &name, uint replaced, const QString &icon, const QString &title,
                               const QString &body, const QStringList &actions, const QVariantMap &hints, int timeout,
                               const QString &program);
    [[nodiscard]] bool withdraw(uint number);

Q_SIGNALS:
    void heldChanged();
    // It is on the screen now. Not for a new text of one that already was.
    void appeared(const Orla::Notice &notice);
    // For the program that sent it.
    void actionInvoked(const QString &program, uint number, const QString &action, const QString &activationToken);
    void closed(const QString &program, uint number, uint reason);

private:
    enum Reason : quint8 { Expired = 1, Dismissed = 2, Withdrawn = 3, Undefined = 4 };

    // What the person does not see.
    struct Origin {
        QString id{};
        QString program{}; // Its connection, or empty when it is gone.
        uint number = 0;
        bool opens = false;    // It has something to do when the person opens the notice.
        bool stays = false;    // On the screen until the person dismisses it.
        bool passing = false;  // It does not go to the list.
        bool resident = false; // It goes on after an action.
        bool listed = false;   // It only goes to the list.
        int drawing = 0;       // The last picture that it asked to be read, among all of them.
        int duration = cardTime;
        qint64 until = 0; // When it leaves the screen, in the time of m_time.
    };

    void serve();
    void put(const Notice &notice, Origin origin, bool silent, bool insistent);
    [[nodiscard]] bool hasRoomForCard();
    void end(const QString &id, Reason reason);
    // The text of Notice::picture for this one, which is the only one that it has from now on.
    [[nodiscard]] QString keepPicture(const QString &id, const QImage &picture);
    void readPicture(const QString &id, const QString &file);
    void setNotices(const QList<Notice> &notices);
    void setCards(const QList<Notice> &cards);
    void edit(const QString &id, const std::function<void(Notice &)> &change);
    void expire();
    void waitForNext();
    void forgetProgram(const QString &program);
    [[nodiscard]] const Notice *find(const QString &id) const;

    QDBusConnection m_bus;
    QDBusServiceWatcher *m_programs;
    NoticePreferences *m_preferences;
    NoticeHistory m_history;
    Identify m_identify;
    ItemModel<Notice> m_all;
    ItemModel<Notice> m_cards;
    QHash<QString, Origin> m_origins;
    QHash<QString, QImage> m_pictures;
    QTimer m_timer;
    // Not of the clock on the wall, which may change.
    QElapsedTimer m_time;
    QList<qint64> m_newCards; // When the last ones came, in m_time.
    QElapsedTimer m_held;
    // Programs keep the number of their notice, and this may start again meanwhile. It never gives one of before to
    // another notice, because it does not give one each second.
    uint m_lastNumber = static_cast<uint>(QDateTime::currentSecsSinceEpoch());
    int m_lastDrawing = 0;
    bool m_serving = false;
};
} // namespace Orla
