#include "displays.h"

#include "pending_call.h"

#include <KScreen/Config>
#include <KScreen/ConfigMonitor>
#include <KScreen/Mode>
#include <KScreen/Output>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingReply>
#include <QLoggingCategory>

#include <algorithm>
#include <array>
#include <cmath>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcDisplays, "orla.displays")

namespace Orla
{
namespace
{
constexpr std::array offeredScales{100, 125, 150, 175, 200, 225, 250, 300};
// Below this, the settings themselves do not fit.
constexpr QSize leastSize{800, 480};

struct Turn {
    int degrees;
    KScreen::Output::Rotation rotation;
};
constexpr std::array turns{Turn{.degrees = 0, .rotation = KScreen::Output::None},
                           Turn{.degrees = 90, .rotation = KScreen::Output::Left},
                           Turn{.degrees = 180, .rotation = KScreen::Output::Inverted},
                           Turn{.degrees = 270, .rotation = KScreen::Output::Right}};

struct SideName {
    QLatin1StringView name;
    DisplaySide side;
};
constexpr std::array sideNames{
    SideName{.name = "right"_L1, .side = DisplaySide::Right}, SideName{.name = "left"_L1, .side = DisplaySide::Left},
    SideName{.name = "above"_L1, .side = DisplaySide::Above}, SideName{.name = "below"_L1, .side = DisplaySide::Below}};
constexpr auto same = "same"_L1;

// Two decimals: 59.94 and 60 Hz are not the same.
double rounded(double rate)
{
    return std::round(rate * 100) / 100;
}

QString text(const QSize &size)
{
    return u"%1x%2"_s.arg(size.width()).arg(size.height());
}

int percentOf(const KScreen::OutputPtr &output)
{
    return qRound(output->scale() * 100);
}

QSize logicalSize(const KScreen::ConfigPtr &config, const KScreen::OutputPtr &output)
{
    return config->logicalSizeForOutputInt(*output);
}

QList<KScreen::OutputPtr> connected(const KScreen::ConfigPtr &config)
{
    QList<KScreen::OutputPtr> result;
    const KScreen::OutputList all = config ? config->outputs() : KScreen::OutputList();
    std::ranges::copy_if(all, std::back_inserter(result),
                         [](const KScreen::OutputPtr &output) { return output->isConnected(); });
    std::ranges::sort(result, {}, &KScreen::Output::name);
    return result;
}

KScreen::OutputPtr named(const KScreen::ConfigPtr &config, const QString &id)
{
    const QList<KScreen::OutputPtr> all = connected(config);
    const auto found = std::ranges::find(all, id, &KScreen::Output::name);
    return found == all.end() ? KScreen::OutputPtr() : *found;
}

// From 1, as libkscreen wants. KWin may count from 0, and that library would then turn off the main monitor.
void number(const KScreen::ConfigPtr &config)
{
    QList<KScreen::OutputPtr> all = connected(config);
    std::ranges::stable_sort(all, {}, &KScreen::Output::priority);
    uint32_t next = 0;
    for (const KScreen::OutputPtr &output : std::as_const(all)) {
        output->setPriority(output->isEnabled() ? ++next : 0);
    }
}

// Those with a picture of their own, the main one first, because it is the one that stays.
QList<DisplayPlace> placesOf(const KScreen::ConfigPtr &config)
{
    QList<KScreen::OutputPtr> all = connected(config);
    all.removeIf(
        [](const KScreen::OutputPtr &output) { return !output->isEnabled() || output->replicationSource() != 0; });
    std::ranges::stable_sort(all, {}, &KScreen::Output::priority);
    QList<DisplayPlace> places;
    for (const KScreen::OutputPtr &output : std::as_const(all)) {
        places.append({.id = output->name(), .area = {output->pos(), logicalSize(config, output)}});
    }
    return places;
}

void setPlaces(const KScreen::ConfigPtr &config, const QList<DisplayPlace> &places)
{
    for (const DisplayPlace &place : places) {
        named(config, place.id)->setPos(place.area.topLeft());
    }
    const QList<KScreen::OutputPtr> all = connected(config);
    for (const KScreen::OutputPtr &output : all) {
        if (const KScreen::OutputPtr source = config->output(output->replicationSource())) {
            output->setPos(source->pos());
        }
    }
}

// The size of a monitor may be another one now.
void giveWay(const KScreen::ConfigPtr &config, const KScreen::OutputPtr &output, const QSize &before)
{
    const QSize now = logicalSize(config, output);
    if (now == before) {
        return;
    }
    QList<DisplayPlace> places = placesOf(config);
    const auto changed = std::ranges::find(places, output->name(), &DisplayPlace::id);
    if (changed == places.end()) {
        return;
    }
    changed->area.setSize(before);
    setPlaces(config, resized(places, output->name(), now));
}

bool setSize(const KScreen::OutputPtr &output, const QString &size)
{
    const double rate = output->currentMode() ? rounded(output->currentMode()->refreshRate()) : 0;
    KScreen::ModePtr best;
    const KScreen::ModeList modes = output->modes();
    for (const KScreen::ModePtr &mode : modes) {
        if (text(mode->size()) != size) {
            continue;
        }
        // The rate in use when it has it, or its fastest one.
        const auto rank = [rate](const KScreen::ModePtr &one) {
            return std::pair(rounded(one->refreshRate()) == rate, one->refreshRate());
        };
        if (!best || rank(mode) > rank(best)) {
            best = mode;
        }
    }
    if (best) {
        output->setCurrentModeId(best->id());
    }
    return !best.isNull();
}

bool setRate(const KScreen::OutputPtr &output, double rate)
{
    const KScreen::ModePtr current = output->currentMode();
    const KScreen::ModeList modes = output->modes();
    const auto found = std::ranges::find_if(modes, [&](const KScreen::ModePtr &mode) {
        return current && mode->size() == current->size() && rounded(mode->refreshRate()) == rounded(rate);
    });
    if (found == modes.end()) {
        return false;
    }
    output->setCurrentModeId((*found)->id());
    return true;
}

QList<int> scalesOf(const KScreen::OutputPtr &output)
{
    QList<int> result;
    const QSize size = output->enforcedModeSize();
    for (const int scale : offeredScales) {
        const QSize logical = size * 100 / scale;
        if (scale == 100 || (logical.width() >= leastSize.width() && logical.height() >= leastSize.height())) {
            result.append(scale);
        }
    }
    if (const int current = percentOf(output); !result.contains(current)) {
        result.insert(std::ranges::lower_bound(result, current), current);
    }
    return result;
}

bool turn(const KScreen::ConfigPtr &config, const KScreen::OutputPtr &output, bool on)
{
    if (output->isEnabled() == on) {
        return true;
    }
    if (on) {
        // After the others, and with its own best mode when it has none.
        const QList<DisplayPlace> places = placesOf(config);
        int end = 0;
        for (const DisplayPlace &place : places) {
            end = std::max(end, place.area.x() + place.area.width());
        }
        if (!output->currentMode()) {
            output->setCurrentModeId(output->preferredModeId());
        }
        output->setReplicationSource(0);
        output->setEnabled(true);
        config->setOutputPriority(output, static_cast<uint32_t>(places.size()) + 1);
        output->setPos({end, 0});
    } else {
        // Without the last one, nobody could turn it on again.
        if (!output->capabilities().testFlag(KScreen::Output::Capability::Disable) ||
            (placesOf(config).size() < 2 && output->replicationSource() == 0)) {
            return false;
        }
        const QList<KScreen::OutputPtr> all = connected(config);
        for (const KScreen::OutputPtr &other : all) {
            if (other->replicationSource() == output->id()) {
                other->setReplicationSource(0);
            }
        }
        output->setEnabled(false);
        config->setOutputPriority(output, 0);
    }
    setPlaces(config, gathered(placesOf(config)));
    return true;
}

bool place(const KScreen::ConfigPtr &config, const KScreen::OutputPtr &output, const QString &wanted)
{
    const KScreen::OutputPtr other = named(config, wanted.section(u':', 1));
    const QString how = wanted.section(u':', 0, 0);
    if (!other || other == output || !other->isEnabled() || !output->isEnabled() || other->replicationSource() != 0) {
        return false;
    }
    if (how == same) {
        // What showed the picture of this one shows the same as it.
        const QList<KScreen::OutputPtr> all = connected(config);
        for (const KScreen::OutputPtr &one : all) {
            if (one == output || one->replicationSource() == output->id()) {
                one->setReplicationSource(other->id());
            }
        }
        setPlaces(config, gathered(placesOf(config)));
        return true;
    }
    const auto side = std::ranges::find(sideNames, how, &SideName::name);
    if (side == sideNames.end()) {
        return false;
    }
    output->setReplicationSource(0);
    setPlaces(config, placedBeside(placesOf(config), output->name(), other->name(), side->side));
    return true;
}
} // namespace

QList<DisplayInfo> displaysOf(const KScreen::ConfigPtr &config)
{
    const QList<DisplayPlace> places = placesOf(config);
    QList<DisplayInfo> result;
    const QList<KScreen::OutputPtr> all = connected(config);
    for (const KScreen::OutputPtr &output : all) {
        const QString model = u"%1 %2"_s.arg(output->vendor(), output->model()).simplified();
        DisplayInfo display{.id = output->name(),
                            .name = output->model().isEmpty() ? output->name() : model,
                            .on = output->isEnabled(),
                            .turnsOff = output->capabilities().testFlag(KScreen::Output::Capability::Disable),
                            .primary = !places.isEmpty() && places.first().id == output->name(),
                            .scale = percentOf(output),
                            .scales = scalesOf(output)};
        QList<QSize> sizes;
        const KScreen::ModePtr current = output->currentMode();
        const KScreen::ModeList modes = output->modes();
        for (const KScreen::ModePtr &mode : modes) {
            if (!sizes.contains(mode->size())) {
                sizes.append(mode->size());
            }
            const double rate = rounded(mode->refreshRate());
            if (current && mode->size() == current->size() && !display.rates.contains(rate)) {
                display.rates.append(rate);
            }
        }
        std::ranges::sort(sizes, std::ranges::greater(), [](const QSize &size) {
            return std::pair(qsizetype{size.width()} * size.height(), size.width());
        });
        std::ranges::transform(sizes, std::back_inserter(display.sizes), text);
        std::ranges::sort(display.rates, std::ranges::greater());
        if (current) {
            display.size = text(current->size());
            display.rate = rounded(current->refreshRate());
        }
        const auto turned = std::ranges::find(turns, output->rotation(), &Turn::rotation);
        display.rotation = turned == turns.end() ? 0 : turned->degrees;
        if (const KScreen::OutputPtr source = config->output(output->replicationSource()); source && display.on) {
            display.place = same + u':' + source->name();
        } else if (const DisplayRelation relation = relationOf(places, display.id); !relation.other.isEmpty()) {
            display.place = std::ranges::find(sideNames, relation.side, &SideName::side)->name + u':' + relation.other;
        }
        result.append(display);
    }
    // Two of the same model need their connectors.
    for (DisplayInfo &one : result) {
        const auto twin = [&one](const DisplayInfo &other) {
            return other.id != one.id && (other.name == one.name || other.name == u"%1 (%2)"_s.arg(one.name, other.id));
        };
        if (std::ranges::any_of(result, twin)) {
            one.name = u"%1 (%2)"_s.arg(one.name, one.id);
        }
    }
    return result;
}

KScreen::ConfigPtr withChange(const KScreen::ConfigPtr &config, const DisplayChange &change)
{
    KScreen::ConfigPtr next = config ? config->clone() : KScreen::ConfigPtr();
    const KScreen::OutputPtr output = named(next, change.id);
    if (!output) {
        return {};
    }
    number(next);
    const QSize before = logicalSize(next, output);
    bool done = false;
    if (change.what == "on"_L1) {
        return turn(next, output, change.value.toBool()) ? next : KScreen::ConfigPtr();
    }
    if (change.what == "place"_L1) {
        return place(next, output, change.value.toString()) ? next : KScreen::ConfigPtr();
    }
    if (change.what == "primary"_L1) {
        if (!output->isEnabled() || output->replicationSource() != 0) {
            return {};
        }
        next->setOutputPriority(output, 1);
        return next;
    }
    if (change.what == "size"_L1) {
        done = setSize(output, change.value.toString());
    } else if (change.what == "rate"_L1) {
        done = setRate(output, change.value.toDouble());
    } else if (change.what == "scale"_L1) {
        done = scalesOf(output).contains(change.value.toInt());
        if (done) {
            output->setScale(change.value.toInt() / 100.0);
        }
    } else if (change.what == "rotation"_L1) {
        const auto turned = std::ranges::find(turns, change.value.toInt(), &Turn::degrees);
        done = turned != turns.end();
        if (done) {
            output->setRotation(turned->rotation);
        }
    }
    if (!done) {
        return {};
    }
    giveWay(next, output, before);
    return next;
}

KScreen::ConfigPtr withValuesOf(const KScreen::ConfigPtr &before, const KScreen::ConfigPtr &now)
{
    KScreen::ConfigPtr result = before->clone();
    // Its number, and the one that it had.
    QHash<int, int> numbers;
    const KScreen::OutputList all = before->outputs();
    for (const KScreen::OutputPtr &old : all) {
        if (now->output(old->id())) {
            continue;
        }
        result->removeOutput(old->id());
        const KScreen::OutputPtr returned = named(now, old->name());
        if (!returned || before->output(returned->id())) {
            continue;
        }
        const KScreen::OutputPtr output = returned->clone();
        if (const KScreen::ModePtr mode = old->currentMode(); mode && setSize(output, text(mode->size()))) {
            setRate(output, mode->refreshRate());
        }
        output->setEnabled(old->isEnabled());
        output->setScale(old->scale());
        output->setRotation(old->rotation());
        output->setPos(old->pos());
        output->setPriority(old->priority());
        output->setReplicationSource(old->replicationSource());
        result->addOutput(output);
        numbers.insert(old->id(), output->id());
    }
    const KScreen::OutputList changed = result->outputs();
    for (const KScreen::OutputPtr &output : changed) {
        output->setReplicationSource(numbers.value(output->replicationSource(), output->replicationSource()));
    }
    return result;
}

Displays::Displays(QObject *parent, const ScreenAccess &access) : QObject(parent)
{
    connect(KScreen::ConfigMonitor::instance(), &KScreen::ConfigMonitor::configurationChanged, this, &Displays::show);
    access.read(this, [this](const KScreen::ConfigPtr &config, const QString &error) {
        if (!config || !error.isEmpty()) {
            qCWarning(lcDisplays) << "No monitors:" << error;
            return;
        }
        m_config = config;
        KScreen::ConfigMonitor::instance()->addConfig(config);
        show();
    });
}

void Displays::show()
{
    if (QList<DisplayInfo> list = displaysOf(m_config); list != m_list) {
        m_list = std::move(list);
        Q_EMIT changed();
    }
}

void Displays::change(const QString &id, const QString &what, const QVariant &value)
{
    QDBusMessage message = QDBusMessage::createMethodCall(u"org.orla.Shell"_s, u"/org/orla/Displays"_s,
                                                          u"org.orla.Displays"_s, u"Change"_s);
    message << id << what << QVariant::fromValue(QDBusVariant(value));
    whenAnswered(QDBusConnection::sessionBus().asyncCall(message), this, [this](const QDBusPendingCall &answer) {
        if (const QDBusPendingReply<bool> reply = answer; reply.isError() || !reply.value()) {
            Q_EMIT refused();
            // What was chosen on the screen goes back to what it is.
            Q_EMIT changed();
        }
    });
}
} // namespace Orla
