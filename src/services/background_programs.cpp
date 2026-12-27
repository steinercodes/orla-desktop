#include "background_programs.h"

#include "notice_text.h"
#include "pending_call.h"
#include "program_picture.h"

#include <QDBusArgument>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDateTime>
#include <QQmlEngine>
#include <QRegularExpression>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto service = "org.kde.StatusNotifierWatcher"_L1;
constexpr auto watcherPath = "/StatusNotifierWatcher"_L1;
constexpr auto itemInterface = "org.kde.StatusNotifierItem"_L1;
constexpr auto propertiesInterface = "org.freedesktop.DBus.Properties"_L1;
constexpr auto usualPath = "/StatusNotifierItem"_L1;
constexpr auto noMenu = "/NO_DBUSMENU"_L1;
constexpr int longestName = 60;
constexpr int longestNote = 120;
constexpr qsizetype longestAddress = 255;
constexpr int patience = 5000; // Milliseconds.
constexpr int calm = 250;      // Some programs change their picture many times in a second.
constexpr int mostSilences = 30;

// (sa(iiay)ss): a picture that is not used, a title and a text.
QString hintOf(const QVariant &value)
{
    const auto argument = value.value<QDBusArgument>();
    if (argument.currentSignature() != "(sa(iiay)ss)"_L1) {
        return {};
    }
    QString icon;
    QString title;
    QString text;
    argument.beginStructure();
    argument >> icon;
    argument.beginArray();
    while (!argument.atEnd()) {
        int width = 0;
        int height = 0;
        QByteArray bytes;
        argument.beginStructure();
        argument >> width >> height >> bytes;
        argument.endStructure();
    }
    argument.endArray();
    argument >> title >> text;
    argument.endStructure();
    // Marks are allowed in the text, and the first line says the most.
    const QString first = plainNotice(text, longestNote).section(u'\n', 0, 0);
    return first.isEmpty() ? plainNoticeLine(title, longestNote) : first;
}
} // namespace

// What the programs of the session call. Its names are those of the standard.
class BackgroundProgramsAdaptor : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.StatusNotifierWatcher")
    Q_PROPERTY(QStringList RegisteredStatusNotifierItems READ items)
    Q_PROPERTY(bool IsStatusNotifierHostRegistered READ hasHost CONSTANT)
    Q_PROPERTY(int ProtocolVersion READ version CONSTANT)

public:
    explicit BackgroundProgramsAdaptor(BackgroundPrograms *programs) : QObject(programs), m_programs(programs)
    {
        connect(programs, &BackgroundPrograms::added, this, &BackgroundProgramsAdaptor::StatusNotifierItemRegistered);
        connect(programs, &BackgroundPrograms::removed, this,
                &BackgroundProgramsAdaptor::StatusNotifierItemUnregistered);
    }

    [[nodiscard]] QStringList items() const
    {
        return m_programs->names();
    }
    [[nodiscard]] static bool hasHost()
    {
        return true;
    }
    [[nodiscard]] static int version()
    {
        return 0;
    }

public Q_SLOTS:
    void RegisterStatusNotifierItem(const QString &name)
    {
        m_programs->add(name, message().service());
    }
    // Orla shows them itself. Another program may also want to, and only has to follow the list.
    void RegisterStatusNotifierHost(const QString & /*name*/) {}

Q_SIGNALS:
    void StatusNotifierItemRegistered(const QString &name);
    void StatusNotifierItemUnregistered(const QString &name);
    void StatusNotifierHostRegistered();
    void StatusNotifierHostUnregistered();

private:
    BackgroundPrograms *m_programs;
};

BackgroundPrograms::BackgroundPrograms(const QDBusConnection &bus, QObject *parent)
    : QObject(parent), m_bus(bus),
      m_programs(new QDBusServiceWatcher({}, bus, QDBusServiceWatcher::WatchForUnregistration, this)), m_menu(bus)
{
    connect(m_programs, &QDBusServiceWatcher::serviceUnregistered, this, &BackgroundPrograms::forget);
    connect(&m_menu, &ProgramMenu::failed, this, [this] { Q_EMIT failed(m_items.value(m_asked).shown.name); });
    if (!m_bus.isConnected()) {
        return;
    }
    for (const auto &news : {"NewTitle"_L1, "NewIcon"_L1, "NewAttentionIcon"_L1, "NewStatus"_L1, "NewToolTip"_L1,
                             "NewMenu"_L1, "NewIconThemePath"_L1}) {
        m_bus.connect({}, {}, itemInterface, news, this, SLOT(itemChanged()));
    }
    m_bus.registerObject(watcherPath, new BackgroundProgramsAdaptor(this),
                         QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals |
                             QDBusConnection::ExportAllProperties);
    auto *owner = new QDBusServiceWatcher(service, bus, QDBusServiceWatcher::WatchForUnregistration, this);
    connect(owner, &QDBusServiceWatcher::serviceUnregistered, this, &BackgroundPrograms::serve);
    serve();
}

BackgroundPrograms::~BackgroundPrograms()
{
    if (m_serving) {
        m_bus.unregisterService(service);
    }
    m_bus.unregisterObject(watcherPath);
}

BackgroundPrograms *BackgroundPrograms::create(QQmlEngine *engine, QJSEngine *)
{
    return new BackgroundPrograms(QDBusConnection::sessionBus(), engine);
}

void BackgroundPrograms::setRecognize(Recognize recognize)
{
    m_recognize = std::move(recognize);
    for (Item &item : m_items) {
        describe(item);
    }
    Q_EMIT changed();
}

// Another list is never pushed aside. When it ends, this one takes its place, and the programs come to it by
// themselves.
void BackgroundPrograms::serve()
{
    const bool before =
        std::exchange(m_serving, m_bus.interface()->registerService(service, QDBusConnectionInterface::DontQueueService,
                                                                    QDBusConnectionInterface::DontAllowReplacement) ==
                                     QDBusConnectionInterface::ServiceRegistered);
    if (before != m_serving) {
        Q_EMIT changed();
    }
}

QList<BackgroundProgram> BackgroundPrograms::all() const
{
    QList<BackgroundProgram> found;
    for (const QString &id : m_order) {
        if (const Item item = m_items.value(id); item.answered) {
            found.append(item.shown);
        }
    }
    return found;
}

QStringList BackgroundPrograms::names() const
{
    QStringList found;
    for (const QString &id : m_order) {
        const Item item = m_items.value(id);
        found.append(item.program + item.path);
    }
    return found;
}

QImage BackgroundPrograms::picture(const QString &id) const
{
    return m_items.value(id).image;
}

// The name is a connection, or a path in the one that calls, or both. Some programs announce one connection from
// another.
void BackgroundPrograms::add(const QString &name, const QString &sender)
{
    static const QRegularExpression valid(uR"(^([:A-Za-z_][A-Za-z0-9_.-]*)?((?:/[A-Za-z0-9_]+)*)$)"_s);
    const auto parts = valid.match(name);
    if (name.isEmpty() || name.size() > longestAddress || !parts.hasMatch()) {
        return;
    }
    const QString path = parts.hasCaptured(2) && !parts.captured(2).isEmpty() ? parts.captured(2) : QString(usualPath);
    const QString connection = parts.captured(1).isEmpty() ? sender : parts.captured(1);
    whenAnswered(m_bus.interface()->asyncCall(u"GetNameOwner"_s, connection), this,
                 [this, path, connection](const QDBusPendingCall &answer) {
                     if (const QDBusPendingReply<QString> owner = answer; !owner.isError()) {
                         meet(owner.value(), path, connection == owner.value() ? QString() : connection);
                     }
                 });
}

void BackgroundPrograms::meet(const QString &program, const QString &path, const QString &name)
{
    // Those that it had before may be gone, and nobody tells that.
    for (const auto &[id, item] : std::as_const(m_items).asKeyValueRange()) {
        if (item.program == program) {
            QMetaObject::invokeMethod(
                this,
                [this, id] {
                    if (m_items.contains(id)) {
                        askSoon(id);
                    }
                },
                Qt::QueuedConnection);
        }
    }
    if (m_order.size() >= most || std::ranges::any_of(std::as_const(m_items), [&](const Item &item) {
            return item.program == program && item.path == path;
        })) {
        return;
    }
    const QString id = QString::number(++m_count);
    m_items.insert(id, {.program = program, .name = name, .path = path, .shown = {.id = id}});
    m_order.append(id);
    m_programs->addWatchedService(program);
    if (!name.isEmpty()) {
        m_programs->addWatchedService(name); // It may leave before its program does.
    }
    Q_EMIT added(program + path);
    whenAnswered(m_bus.interface()->asyncCall(u"GetConnectionUnixProcessID"_s, program), this,
                 [this, id](const QDBusPendingCall &answer) {
                     const auto item = m_items.find(id);
                     if (item == m_items.end()) {
                         return;
                     }
                     const QDBusPendingReply<uint> number = answer;
                     if (number.isError()) {
                         // It ended before anybody could watch it.
                         forget(item->program);
                         return;
                     }
                     item->process = processOf(number.value());
                     ask(id);
                 });
}

void BackgroundPrograms::forget(const QString &program)
{
    m_programs->removeWatchedService(program);
    const QStringList before = m_order;
    for (const QString &id : before) {
        if (const Item item = m_items.value(id); item.program == program || item.name == program) {
            remove(id);
        }
    }
}

void BackgroundPrograms::remove(const QString &id)
{
    const Item item = m_items.take(id);
    m_order.removeOne(id);
    if (!item.name.isEmpty()) {
        m_programs->removeWatchedService(item.name);
    }
    Q_EMIT removed(item.program + item.path);
    Q_EMIT changed();
}

void BackgroundPrograms::itemChanged()
{
    const QString program = message().service();
    const QString path = message().path();
    for (const auto &[id, item] : std::as_const(m_items).asKeyValueRange()) {
        if (item.program == program && item.path == path) {
            askSoon(id);
            return;
        }
    }
}

void BackgroundPrograms::askSoon(const QString &id)
{
    Item &item = m_items[id];
    if (item.waits) {
        return;
    }
    const qint64 passed = QDateTime::currentMSecsSinceEpoch() - item.asked;
    item.waits = true;
    QTimer::singleShot(std::clamp<qint64>(calm - passed, 0, calm), this, [this, id] {
        if (m_items.contains(id)) {
            m_items[id].waits = false;
            ask(id);
        }
    });
}

void BackgroundPrograms::ask(const QString &id)
{
    Item &item = m_items[id];
    item.asked = QDateTime::currentMSecsSinceEpoch();
    const int question = ++item.question;
    QDBusMessage message = QDBusMessage::createMethodCall(item.program, item.path, propertiesInterface, u"GetAll"_s);
    message << QString(itemInterface);
    whenAnswered(m_bus.asyncCall(message, patience), this, [this, id, question](const QDBusPendingCall &answer) {
        const auto place = m_items.find(id);
        const QDBusPendingReply<QVariantMap> known = answer;
        // One that does not answer is not there for the person either.
        if (place == m_items.end() || place->question != question) {
            return;
        }
        if (known.isError()) {
            // The program goes on without it. One that only had no time stays as it was.
            if (!wasSilent(answer)) {
                if (place->answered) {
                    remove(id);
                }
            } else if (!place->answered && ++place->silences < mostSilences) {
                // One that is busy when the session starts is not seen until it answers.
                QTimer::singleShot(pauseAfterSilence, this, [this, id, question] {
                    if (const auto still = m_items.constFind(id);
                        still != m_items.cend() && still->question == question) {
                        ask(id);
                    }
                });
            }
            return;
        }
        place->known = known.value();
        place->answered = true;
        describe(*place);
        Q_EMIT changed();
    });
}

void BackgroundPrograms::describe(Item &item)
{
    const auto text = [&item](const QString &name) { return item.known.value(name).toString(); };
    const KnownProgram known = m_recognize ? m_recognize(item.process) : KnownProgram();
    BackgroundProgram &shown = item.shown;
    shown.application = known.application;
    shown.urgent = text(u"Status"_s) == "NeedsAttention"_L1;
    // Its own title is often a code, or nothing.
    const QString title = plainNoticeLine(text(u"Title"_s), longestName);
    const QString hint = hintOf(item.known.value(u"ToolTip"_s));
    shown.name = !known.name.isEmpty() ? known.name
                 : !title.isEmpty()    ? title
                 : !hint.isEmpty()     ? hint
                                       : plainNoticeLine(item.process.program, longestName);
    shown.note = hint != shown.name ? hint : title != shown.name ? title : QString();

    const QImage image = programPicture(item.known, shown.urgent);
    if (image != item.image) {
        item.image = image;
    }
    shown.picture = image.isNull() ? QString() : u"%1/%2"_s.arg(shown.id).arg(item.image.cacheKey());
    shown.bright = !image.isNull() && isBright(image);

    item.menu = item.known.value(u"Menu"_s).value<QDBusObjectPath>().path();
    shown.hasMenu = item.menu.size() > 1 && item.menu != noMenu;
    shown.onlyMenu = item.known.value(u"ItemIsMenu"_s).toBool();
}

QDBusPendingCall BackgroundPrograms::call(const Item &item, const QString &method, const QVariantList &arguments) const
{
    QDBusMessage message = QDBusMessage::createMethodCall(item.program, item.path, itemInterface, method);
    message.setArguments(arguments);
    return m_bus.asyncCall(message, patience);
}

void BackgroundPrograms::use(const QString &id, const QString &activationToken, const QPoint &place)
{
    const Item item = m_items.value(id);
    if (item.program.isEmpty()) {
        return;
    }
    if (item.shown.onlyMenu) {
        openMenu(id, place);
        return;
    }
    prepare(id, activationToken);
    whenAnswered(call(item, u"Activate"_s, {place.x(), place.y()}), this,
                 [this, id, place](const QDBusPendingCall &answer) {
                     // Many programs only have a menu, and do not say so. Of others it is not there any more.
                     if (answer.isError()) {
                         openMenu(id, place);
                         if (m_items.contains(id)) {
                             askSoon(id);
                         }
                     } else {
                         Q_EMIT used(id);
                     }
                 });
}

void BackgroundPrograms::prepare(const QString &id, const QString &activationToken)
{
    if (const Item item = m_items.value(id); !item.program.isEmpty() && !activationToken.isEmpty()) {
        (void)call(item, u"ProvideXdgActivationToken"_s, {activationToken});
    }
}

void BackgroundPrograms::openMenu(const QString &id, const QPoint &place)
{
    const Item item = m_items.value(id);
    if (item.program.isEmpty()) {
        return;
    }
    if (item.shown.hasMenu) {
        m_asked = id;
        m_menu.open(item.program, item.menu);
        return;
    }
    // It draws its own.
    whenAnswered(call(item, u"ContextMenu"_s, {place.x(), place.y()}), this,
                 [this, id, name = item.shown.name](const QDBusPendingCall &answer) {
                     if (answer.isError()) {
                         Q_EMIT failed(name);
                         if (m_items.contains(id)) {
                             askSoon(id); // Whether it still is there.
                         }
                     }
                 });
}
} // namespace Orla

#include "background_programs.moc"
