#include "display_keeper.h"

#include "own_bus.h"

#include <KScreen/Config>

#include <QLoggingCategory>
#include <QQmlEngine>

using namespace Qt::StringLiterals;

Q_DECLARE_LOGGING_CATEGORY(lcDisplays)

namespace Orla
{
DisplayKeeper::DisplayKeeper(Displays *displays, ScreenAccess access, QObject *parent)
    : QObject(parent), m_displays(displays), m_access(std::move(access))
{
    m_second.setInterval(std::chrono::seconds(1));
    connect(&m_second, &QTimer::timeout, this, [this] {
        if (--m_seconds <= 0) {
            undo();
        } else {
            Q_EMIT changed();
        }
    });
    connect(m_displays, &Displays::changed, this, &DisplayKeeper::look);
    if (!ownBus().registerObject(u"/org/orla/Displays"_s, this, QDBusConnection::ExportScriptableSlots)) {
        qCWarning(lcDisplays) << "The settings cannot change the monitors";
    }
}

DisplayKeeper *DisplayKeeper::create(QQmlEngine *engine, QJSEngine *)
{
    return new DisplayKeeper(engine->singletonInstance<Displays *>("Orla.Services", "Displays"),
                             ScreenAccess::ofCompositor(), engine);
}

bool DisplayKeeper::Change(const QString &id, const QString &what, const QDBusVariant &value)
{
    const DisplayChange change{.id = id, .what = what, .value = value.variant()};
    // One after the other: the second would not know what the first did.
    const KScreen::ConfigPtr next = m_writing ? KScreen::ConfigPtr() : withChange(m_displays->config(), change);
    if (!next) {
        return false;
    }
    // As it already is: nothing to write, and nothing to ask.
    if (displaysOf(next) == displaysOf(m_displays->config())) {
        return true;
    }
    // What the person chooses now is worth more than what was before.
    m_absent.reset();
    // Two changes without an answer in between go back together.
    const KScreen::ConfigPtr before = m_before ? m_before : m_displays->config()->clone();
    write(next, [this, before, risky = change.isRisky()](bool done) {
        if (!done) {
            Q_EMIT failed();
        } else if (risky) {
            m_before = before;
            wait();
        }
    });
    return true;
}

void DisplayKeeper::wait()
{
    m_seconds = static_cast<int>(time.count());
    m_second.start();
    Q_EMIT changed();
}

void DisplayKeeper::keep()
{
    m_second.stop();
    m_before.reset();
    Q_EMIT changed();
}

void DisplayKeeper::undo()
{
    const KScreen::ConfigPtr before = m_before;
    keep();
    if (before) {
        giveBack(before);
    }
}

void DisplayKeeper::giveBack(const KScreen::ConfigPtr &before)
{
    const KScreen::ConfigPtr next = withValuesOf(before, m_displays->config());
    m_absent = next->outputs().size() < before->outputs().size() ? before : KScreen::ConfigPtr();
    write(next, [this](bool done) {
        if (!done) {
            Q_EMIT failed();
        }
        look();
    });
}

// One that was unplugged may be there again.
void DisplayKeeper::look()
{
    if (m_absent && !m_writing &&
        withValuesOf(m_absent, m_displays->config())->outputs().size() == m_absent->outputs().size()) {
        giveBack(m_absent);
    }
}

void DisplayKeeper::write(const KScreen::ConfigPtr &config, const std::function<void(bool done)> &then)
{
    m_writing = true;
    m_access.write(this, config, [this, then](const QString &error) {
        m_writing = false;
        if (!error.isEmpty()) {
            qCWarning(lcDisplays) << "The monitors did not change:" << error;
        }
        then(error.isEmpty());
    });
}
} // namespace Orla
