#include "notices.h"

#include "appearance_settings.h"
#include "notice_picture.h"
#include "notice_text.h"

#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusServiceWatcher>
#include <QFileInfo>
#include <QQmlEngine>
#include <QtConcurrentRun>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto service = "org.freedesktop.Notifications"_L1;
constexpr auto path = "/org/freedesktop/Notifications"_L1;
constexpr auto defaultAction = "default"_L1;
constexpr auto suffix = ".desktop"_L1;
constexpr int shortestTime = 2000; // Milliseconds. Less than this nobody can read.
constexpr int longestTime = 60000;
constexpr int afterHeld = 2000;
constexpr int longestKey = 200;

QString shortKey(const QString &text)
{
    return text.size() <= longestKey ? text : QString();
}

QString entryOf(const QVariantMap &hints)
{
    QString entry = shortKey(hints.value("desktop-entry"_L1).toString());
    if (entry.endsWith(suffix)) {
        entry.chop(suffix.size());
    }
    // The name of a file, never a way to another folder.
    return entry.contains(u'/') ? QString() : entry;
}
} // namespace

// What the other programs of the session call. Its names are those of the standard.
class NoticesAdaptor : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")

public:
    explicit NoticesAdaptor(Notices *notices) : QObject(notices), m_notices(notices) {}

public Q_SLOTS:
    [[nodiscard]] QStringList GetCapabilities() const // NOLINT(readability-convert-member-functions-to-static)
    {
        return {u"actions"_s, u"body"_s, u"icon-static"_s, u"persistence"_s, u"sound"_s};
    }
    // NOLINTNEXTLINE(readability-convert-member-functions-to-static)
    [[nodiscard]] QString GetServerInformation(QString &vendor, QString &version, QString &standard) const
    {
        vendor = u"Orla"_s;
        version = QStringLiteral(ORLA_VERSION);
        standard = u"1.2"_s;
        return u"Orla"_s;
    }
    [[nodiscard]] uint Notify(const QString &name, uint replaced, const QString &icon, const QString &title,
                              const QString &body, const QStringList &actions, const QVariantMap &hints, int timeout)
    {
        return m_notices->receive(name, replaced, icon, title, body, actions, hints, timeout, message().service());
    }
    void CloseNotification(uint number)
    {
        if (!m_notices->withdraw(number)) {
            sendErrorReply(QDBusError::InvalidArgs, u"There is no such notification"_s);
        }
    }

private:
    Notices *m_notices;
};

Notices::Notices(const QDBusConnection &bus, NoticePreferences *preferences, const QString &file, QObject *parent)
    : NoticeSource(parent), m_bus(bus),
      m_programs(new QDBusServiceWatcher({}, bus, QDBusServiceWatcher::WatchForUnregistration, this)),
      m_preferences(preferences), m_history(file)
{
    m_time.start();
    m_all.setItems(m_history.read());
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, &Notices::expire);
    connect(m_programs, &QDBusServiceWatcher::serviceUnregistered, this, &Notices::forgetProgram);
    // Only to the program that sent the notice: the others have no business with what the person does.
    const auto tellProgram = [this](const QString &program, const QString &name, const QVariantList &arguments) {
        if (!program.isEmpty()) {
            QDBusMessage signal = QDBusMessage::createTargetedSignal(program, path, service, name);
            signal.setArguments(arguments);
            m_bus.send(signal);
        }
    };
    connect(this, &Notices::actionInvoked, this,
            [tellProgram](const QString &program, uint number, const QString &action, const QString &token) {
                if (!token.isEmpty()) {
                    tellProgram(program, u"ActivationToken"_s, {number, token});
                }
                tellProgram(program, u"ActionInvoked"_s, {number, action});
            });
    connect(this, &Notices::closed, this, [tellProgram](const QString &program, uint number, uint reason) {
        tellProgram(program, u"NotificationClosed"_s, {number, reason});
    });
    if (!bus.isConnected()) {
        return;
    }
    m_bus.registerObject(path, new NoticesAdaptor(this), QDBusConnection::ExportAllSlots);
    auto *owner = new QDBusServiceWatcher(service, bus, QDBusServiceWatcher::WatchForUnregistration, this);
    connect(owner, &QDBusServiceWatcher::serviceUnregistered, this, &Notices::serve);
    serve();
}

Notices::~Notices()
{
    if (m_serving) {
        m_bus.unregisterService(service);
    }
    m_bus.unregisterObject(path);
}

Notices *Notices::create(QQmlEngine *engine, QJSEngine *)
{
    return new Notices(QDBusConnection::sessionBus(),
                       engine->singletonInstance<NoticePreferences *>("Orla.Services", "NoticePreferences"),
                       usesDefaultPreferences() ? QString() : NoticeHistory::usualFile(), engine);
}

void Notices::setIdentify(Identify identify)
{
    m_identify = std::move(identify);
    const auto recognized = [this](QList<Notice> notices) {
        for (Notice &notice : notices) {
            if (notice.application.isEmpty()) {
                continue;
            }
            const QString entry =
                notice.application.endsWith(suffix) ? notice.application.chopped(suffix.size()) : notice.application;
            const NoticeSender sender = m_identify(entry, notice.name);
            const bool isThere = sender.application == notice.application;
            notice.icon = isThere ? sender.icon : QString();
            notice.ownIcon = isThere && sender.ownIcon;
        }
        return notices;
    };
    setNotices(recognized(m_all.items()));
    m_cards.setItems(recognized(m_cards.items()));
    Q_EMIT changed();
}

// Another server is never pushed aside. When it ends, this one takes its place.
void Notices::serve()
{
    const bool before =
        std::exchange(m_serving, m_bus.interface()->registerService(service, QDBusConnectionInterface::DontQueueService,
                                                                    QDBusConnectionInterface::DontAllowReplacement) ==
                                     QDBusConnectionInterface::ServiceRegistered);
    if (before != m_serving) {
        Q_EMIT changed();
    }
}

int Notices::unread() const
{
    return static_cast<int>(std::ranges::count(m_all.items(), false, &Notice::read));
}

QList<Notice> Notices::latest(int amount) const
{
    QList<Notice> result;
    for (const Notice &one : m_all.items()) {
        if (!one.read && result.size() < amount) {
            result.append(one);
        }
    }
    return result;
}

Notice Notices::named(const QString &id) const
{
    const Notice *found = find(id);
    return found ? *found : Notice();
}

const Notice *Notices::find(const QString &id) const
{
    for (const auto *model : {&m_all, &m_cards}) {
        if (const auto found = std::ranges::find(model->items(), id, &Notice::id); found != model->items().cend()) {
            return &*found;
        }
    }
    return nullptr;
}

uint Notices::receive(const QString &name, uint replaced, const QString &icon, const QString &title,
                      const QString &body, const QStringList &actions, const QVariantMap &hints, int timeout,
                      const QString &program)
{
    Notice notice{.title = plainNoticeLine(title, longestNoticeTitle),
                  .body = plainNotice(body, longestNoticeBody),
                  .at = QDateTime::currentDateTime(),
                  .urgent = hints.value("urgency"_L1).toInt() == 2,
                  .lock = noticeLock(hints.value("x-orla-lock"_L1).toString())};
    const QString entry = entryOf(hints);
    const QString called = plainNoticeLine(name, longestNoticeAction);
    const NoticeSender sender =
        m_identify ? m_identify(entry, called) : NoticeSender{.application = entry, .name = called};
    notice.application = sender.application;
    notice.ownIcon = sender.ownIcon;
    notice.name = !sender.name.isEmpty() ? sender.name : !called.isEmpty() ? called : entry;
    notice.sender = notice.application.isEmpty() ? "name:"_L1 + notice.name : notice.application;
    if (notice.title.isEmpty()) {
        // The standard asks for a title, and some programs only have a text.
        notice.title = notice.name;
    }

    const auto known = std::ranges::find_if(
        m_origins, [replaced](const Origin &one) { return replaced != 0 && one.number == replaced; });
    Origin origin{.id = known != m_origins.end() ? known->id : QString(),
                  .program = program,
                  .number = known != m_origins.end() ? replaced : ++m_lastNumber,
                  .stays = notice.urgent || timeout == 0,
                  .passing = hints.value("transient"_L1).toBool(),
                  .resident = hints.value("resident"_L1).toBool(),
                  .duration = timeout > 0 ? std::clamp(timeout, shortestTime, longestTime) : cardTime};
    for (qsizetype i = 0; i + 1 < actions.size(); i += 2) {
        const QString label = plainNoticeLine(actions[i + 1], longestNoticeAction);
        if (actions[i] == defaultAction) {
            origin.opens = true;
        } else if (!label.isEmpty() && actions[i].size() <= longestKey && notice.actions.size() < mostNoticeActions) {
            notice.actions.append({.id = actions[i], .name = label});
        }
    }
    if (origin.id.isEmpty()) {
        origin.id = u"%1-%2"_s.arg(notice.at.toMSecsSinceEpoch()).arg(origin.number);
    }
    notice.id = origin.id;

    // A path is a picture of this notice; a name is one of the icon theme.
    const NoticePicture picture = noticePicture(hints, icon);
    if (!QUrl(icon).isLocalFile() && !QFileInfo(icon).isAbsolute()) {
        notice.icon = shortKey(icon);
    }
    if (!sender.icon.isEmpty()) {
        notice.icon = sender.icon;
    }
    if (picture.file.isEmpty()) {
        notice.picture = keepPicture(notice.id, picture.image);
    } else {
        // The one that it had stays until this one is read.
        const Notice *before = find(notice.id);
        notice.picture = before != nullptr ? before->picture : QString();
        origin.drawing = ++m_lastDrawing;
    }
    if (!program.isEmpty()) {
        m_programs->addWatchedService(program);
    }
    m_preferences->meet(notice.sender);
    origin.listed = hints.value("x-orla-only-list"_L1).toBool() && !origin.passing;
    put(notice, origin, hints.value("suppress-sound"_L1).toBool(), false);
    if (!picture.file.isEmpty()) {
        readPicture(notice.id, picture.file);
    }
    return origin.number;
}

QString Notices::keepPicture(const QString &id, const QImage &picture)
{
    if (picture.isNull()) {
        m_pictures.remove(id);
        return {};
    }
    m_pictures.insert(id, picture);
    return u"%1/%2"_s.arg(id).arg(picture.cacheKey());
}

// A whole screenshot takes several frames.
void Notices::readPicture(const QString &id, const QString &file)
{
    QtConcurrent::run(&noticePictureFrom, file).then(this, [this, id, drawing = m_lastDrawing](const QImage &picture) {
        const auto origin = m_origins.constFind(id);
        // It may be gone, or have another one by now.
        if (origin != m_origins.cend() && origin->drawing == drawing) {
            edit(id, [this, &id, text = keepPicture(id, picture)](Notice &notice) { notice.picture = text; });
        }
    });
}

void Notices::tell(const QString &name, const QString &title, const QString &body, const QString &application,
                   bool urgent, const QList<NoticeAction> &actions)
{
    const QString id = "orla-"_L1 + name;
    m_pictures.remove(id);
    // Whether another one of this subject was there does not matter: this is news.
    end(id, Undefined);
    const NoticeSender about = m_identify && application.endsWith(suffix)
                                   ? m_identify(application.chopped(suffix.size()), {})
                                   : NoticeSender();
    const bool hasSender = !about.application.isEmpty();
    if (hasSender) {
        m_preferences->meet(about.application);
    }
    put({.id = id,
         .sender = hasSender ? about.application : u"orla"_s,
         .application = application,
         .name = hasSender ? about.name : u"Orla"_s,
         .icon = about.icon,
         .ownIcon = about.ownIcon,
         .title = plainNoticeLine(title, longestNoticeTitle),
         .body = plainNotice(body, longestNoticeBody),
         .at = QDateTime::currentDateTime(),
         .urgent = urgent,
         .actions = actions},
        {.id = id, .stays = urgent}, false, urgent);
}

// Nobody can read more, and a program that never stops may not cover the screen or keep the computer busy.
bool Notices::hasRoomForCard()
{
    const qint64 now = m_time.elapsed();
    m_newCards.removeIf([now](qint64 time) { return now - time >= 1000; });
    if (m_newCards.size() >= mostCardsInASecond) {
        return false;
    }
    m_newCards.append(now);
    return true;
}

void Notices::put(const Notice &notice, Origin origin, bool silent, bool insistent)
{
    const bool wasCard = std::ranges::contains(m_cards.items(), notice.id, &Notice::id);
    const bool shown =
        !origin.listed && !m_preferences->isMuted(notice.sender) &&
        (insistent || (!m_preferences->isQuiet() && (wasCard || notice.sender == "orla"_L1 || hasRoomForCard())));
    origin.until = m_time.elapsed() + origin.duration;
    m_origins.insert(notice.id, origin);

    if (!origin.passing) {
        QList<Notice> all = m_all.items();
        all.removeIf([&notice](const Notice &other) { return other.id == notice.id; });
        all.prepend(notice);
        setNotices(all);
    }
    if (shown || wasCard) {
        QList<Notice> cards = m_cards.items();
        if (wasCard) {
            // In its place, so that what the person is reading does not jump.
            *std::ranges::find(cards, notice.id, &Notice::id) = notice;
        } else {
            cards.append(notice);
        }
        while (cards.size() > mostCards) {
            // The oldest one, but those that wait for the person only when there are no others.
            const auto old = std::find_if(cards.cbegin(), cards.cend() - 1,
                                          [this](const Notice &card) { return !m_origins.value(card.id).stays; });
            cards.erase(old == cards.cend() - 1 ? cards.cbegin() : old);
        }
        setCards(cards);
    } else if (origin.passing) {
        // Nobody will ever see it.
        end(notice.id, Expired);
    }
    Q_EMIT changed();
    if (shown && !wasCard && !silent) {
        Q_EMIT appeared(notice);
    }
}

bool Notices::open(const QString &id, const QString &activationToken)
{
    const Origin origin = m_origins.value(id);
    if (origin.opens && !origin.program.isEmpty()) {
        choose(id, defaultAction, activationToken);
        return true;
    }
    setRead(id, true);
    dismiss(id);
    return false;
}

void Notices::choose(const QString &id, const QString &action, const QString &activationToken)
{
    const Origin origin = m_origins.value(id);
    const Notice *notice = find(id);
    if (!notice || origin.program.isEmpty() ||
        (action == defaultAction ? !origin.opens
                                 : !std::ranges::contains(notice->actions, action, &NoticeAction::id))) {
        return;
    }
    setRead(id, true);
    Q_EMIT actionInvoked(origin.program, origin.number, action, activationToken);
    if (origin.resident) {
        return;
    }
    // For the program it is over. The person still has it in the list.
    Q_EMIT closed(origin.program, origin.number, Dismissed);
    if (!std::ranges::contains(m_all.items(), id, &Notice::id)) {
        m_origins[id].program.clear();
        end(id, Dismissed);
        Q_EMIT changed();
        return;
    }
    m_origins.remove(id);
    edit(id, [](Notice &one) { one.actions.clear(); });
    dismiss(id);
}

void Notices::dismiss(const QString &id)
{
    QList<Notice> cards = m_cards.items();
    if (cards.removeIf([&id](const Notice &card) { return card.id == id; }) == 0) {
        return;
    }
    setCards(cards);
    if (!std::ranges::contains(m_all.items(), id, &Notice::id)) {
        end(id, Dismissed);
    }
    Q_EMIT changed();
}

void Notices::remove(const QString &id)
{
    end(id, Dismissed);
    Q_EMIT changed();
}

bool Notices::withdraw(uint number)
{
    const auto known = std::ranges::find(m_origins, number, &Origin::number);
    if (number == 0 || known == m_origins.end()) {
        return false;
    }
    end(QString(known->id), Withdrawn);
    Q_EMIT changed();
    return true;
}

void Notices::setRead(const QString &id, bool read)
{
    edit(id, [read](Notice &notice) { notice.read = read; });
}

void Notices::readAll()
{
    QList<Notice> all = m_all.items();
    for (Notice &notice : all) {
        notice.read = true;
    }
    setNotices(all);
    Q_EMIT changed();
}

void Notices::clear()
{
    const QList<Notice> all = m_all.items();
    for (const Notice &notice : all) {
        end(notice.id, Dismissed);
    }
    // Also what a damaged file had.
    m_history.write({});
    Q_EMIT changed();
}

void Notices::setHeld(bool held)
{
    if (held == isHeld()) {
        return;
    }
    if (held) {
        m_held.start();
    } else {
        // The time stood still, and there is always some left to move the pointer back.
        const qint64 pause = m_held.elapsed();
        m_held.invalidate();
        for (const Notice &card : m_cards.items()) {
            Origin &origin = m_origins[card.id];
            origin.until = std::max(origin.until + pause, m_time.elapsed() + afterHeld);
        }
    }
    waitForNext();
    Q_EMIT heldChanged();
}

// It leaves the screen, the list and the memory.
void Notices::end(const QString &id, Reason reason)
{
    const Origin origin = m_origins.take(id);
    m_pictures.remove(id);
    QList<Notice> all = m_all.items();
    QList<Notice> cards = m_cards.items();
    const auto same = [&id](const Notice &notice) { return notice.id == id; };
    if (all.removeIf(same) > 0) {
        setNotices(all);
    }
    if (cards.removeIf(same) > 0) {
        setCards(cards);
    }
    if (!origin.program.isEmpty()) {
        Q_EMIT closed(origin.program, origin.number, reason);
    }
}

void Notices::setNotices(const QList<Notice> &notices)
{
    QList<Notice> kept = notices;
    while (kept.size() > mostNotices) {
        const QString id = kept.takeLast().id;
        const Origin origin = m_origins.value(id);
        if (std::ranges::contains(m_cards.items(), id, &Notice::id)) {
            continue; // It is still on the screen, and ends with its card.
        }
        m_origins.remove(id);
        m_pictures.remove(id);
        if (!origin.program.isEmpty()) {
            Q_EMIT closed(origin.program, origin.number, Undefined);
        }
    }
    if (kept != m_all.items()) {
        m_all.setItems(kept);
        m_history.write(kept);
    }
}

void Notices::setCards(const QList<Notice> &cards)
{
    m_cards.setItems(cards);
    waitForNext();
}

void Notices::edit(const QString &id, const std::function<void(Notice &)> &change)
{
    const auto changed = [&id, &change](QList<Notice> notices) {
        if (const auto found = std::ranges::find(notices, id, &Notice::id); found != notices.end()) {
            change(*found);
        }
        return notices;
    };
    setNotices(changed(m_all.items()));
    m_cards.setItems(changed(m_cards.items()));
    Q_EMIT this->changed();
}

void Notices::expire()
{
    QList<Notice> cards = m_cards.items();
    QStringList over;
    cards.removeIf([this, &over](const Notice &card) {
        const Origin origin = m_origins.value(card.id);
        const bool gone = !origin.stays && origin.until <= m_time.elapsed();
        if (gone && !std::ranges::contains(m_all.items(), card.id, &Notice::id)) {
            over.append(card.id);
        }
        return gone;
    });
    setCards(cards);
    // The others stay in the list, where the person can still answer them.
    for (const QString &id : std::as_const(over)) {
        end(id, Expired);
    }
    Q_EMIT changed();
}

void Notices::waitForNext()
{
    m_timer.stop();
    if (isHeld()) {
        return;
    }
    std::optional<qint64> next;
    for (const Notice &card : m_cards.items()) {
        if (const Origin origin = m_origins.value(card.id); !origin.stays) {
            next = std::min(next.value_or(origin.until), origin.until);
        }
    }
    if (next) {
        m_timer.start(static_cast<int>(std::max<qint64>(*next - m_time.elapsed(), 0)) + 1);
    }
}

// Nobody is there any more to answer to its buttons.
void Notices::forgetProgram(const QString &program)
{
    m_programs->removeWatchedService(program);
    QStringList orphans;
    for (Origin &origin : m_origins) {
        if (origin.program == program) {
            origin.program.clear();
            orphans.append(origin.id);
        }
    }
    for (const QString &id : std::as_const(orphans)) {
        edit(id, [](Notice &notice) { notice.actions.clear(); });
    }
}
} // namespace Orla

#include "notices.moc"
