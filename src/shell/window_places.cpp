#include "window_places.h"

#include "desktop_settings.h"
#include "own_bus.h"

#include <QDBusConnectionInterface>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLoggingCategory>

#include <algorithm>
#include <array>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

Q_DECLARE_LOGGING_CATEGORY(lcShell)

namespace Orla
{
namespace
{
constexpr double largestPosition = 65536;

bool isPlace(const QVariantList &place)
{
    if (place.size() != 4) {
        return false;
    }
    std::array<double, 4> parts{};
    for (qsizetype i = 0; i < 4; ++i) {
        bool isNumber = false;
        parts[static_cast<std::size_t>(i)] = place[i].toDouble(&isNumber);
        if (!isNumber) {
            return false;
        }
    }
    const auto [x, y, width, height] = parts;
    constexpr double most = 1.001; // Thirds do not add up to exactly 1.
    return x >= 0 && y >= 0 && width > 0 && height > 0 && x + width <= most && y + height <= most;
}

std::optional<ScreenPart> parsePart(const QJsonObject &object)
{
    const QString output = object["output"_L1].toString();
    const QJsonArray area = object["area"_L1].toArray();
    if (output.isEmpty() || area.size() != 4 || std::ranges::any_of(area, [](const QJsonValue &value) {
            return !value.isDouble() || std::abs(value.toDouble()) > largestPosition;
        })) {
        return std::nullopt;
    }
    const auto at = [&area](qsizetype i) { return qRound(area[i].toDouble()); };
    const QRect rect(at(0), at(1), at(2), at(3));
    return rect.isEmpty() ? std::nullopt : std::optional(ScreenPart{.output = output, .area = rect});
}
} // namespace

WindowPlaces::WindowPlaces(DesktopSettings &settings, std::chrono::milliseconds wait, QObject *parent)
    : QObject(parent), m_settings(settings), m_told(settings.desktop())
{
    m_renewal.setSingleShot(true);
    m_renewal.setInterval(wait);
    connect(&m_renewal, &QTimer::timeout, this, &WindowPlaces::answer);
    m_absence.setSingleShot(true);
    m_absence.setInterval(2s);
    connect(&m_absence, &QTimer::timeout, this, [this] { setAvailable(false); });
    connect(&m_settings, &DesktopSettings::changed, this, &WindowPlaces::tellPreferences);
    if (!ownBus().registerObject(u"/org/orla/Windows"_s, this, QDBusConnection::ExportScriptableSlots)) {
        qCWarning(lcShell) << "The compositor cannot reach the shell: windows have no places";
    }
}

WindowPlaces *WindowPlaces::create(QQmlEngine *engine, QJSEngine *)
{
    auto *settings = engine->singletonInstance<DesktopSettings *>("Orla.Settings", "Desktop");
    return settings ? new WindowPlaces(*settings, longestWait, engine) : nullptr;
}

void WindowPlaces::take(const QString &window, const QVariantList &place, const QVariantList &rest,
                        const QString &output)
{
    if (window.isEmpty() || !isPlace(place) ||
        !std::ranges::all_of(rest, [](const QVariant &other) { return isPlace(other.toList()); })) {
        qCWarning(lcShell) << "Not a place for a window:" << place << rest;
        return;
    }
    order({{"take"_L1, QJsonObject{{"window"_L1, window},
                                   {"place"_L1, QJsonArray::fromVariantList(place)},
                                   {"rest"_L1, rest.isEmpty() ? QJsonValue() : QJsonArray::fromVariantList(rest)},
                                   {"output"_L1, output}}}});
}

void WindowPlaces::arrange(const QString &kind, const QString &output)
{
    if (kind == "grid"_L1 || kind == "columns"_L1 || kind == "cascade"_L1) {
        order({{"arrange"_L1, QJsonObject{{"kind"_L1, kind}, {"output"_L1, output}}}});
    }
}

void WindowPlaces::moveDesktop(const QString &desktop, int position)
{
    if (!desktop.isEmpty() && position >= 0) {
        order({{"desktop"_L1, QJsonObject{{"id"_L1, desktop}, {"position"_L1, position}}}});
    }
}

void WindowPlaces::fill(const QString &window)
{
    if (m_offeredWindows.contains(window)) {
        const QString output = m_offer.output;
        const QVariantList place = m_offeredPlace;
        const QVariantList rest = m_offeredRest;
        dismiss();
        take(window, place, rest, output);
    }
}

void WindowPlaces::dismiss()
{
    setOffer({}, {}, {}, {});
}

QString WindowPlaces::Wait(bool fresh)
{
    if (!isFromCompositor()) {
        return {};
    }
    if (fresh) {
        m_orders = {};
        answer(); // The question of a script that is gone. It gets nothing of what is for this one.
        m_told = m_settings.desktop();
        m_orders = {preferences(false)}; // The others were for a script that is gone.
        setPreview({});
        dismiss();
    }
    answer(); // An older question that nobody waits for any more.
    setDelayedReply(true);
    m_waiting = message();
    m_absence.stop();
    setAvailable(true);
    if (m_orders.isEmpty()) {
        m_renewal.start();
    } else {
        answer();
    }
    return {};
}

void WindowPlaces::Report(const QString &news)
{
    if (!isFromCompositor()) {
        return;
    }
    const QJsonObject told = QJsonDocument::fromJson(news.toUtf8()).object();
    if (const QJsonValue preview = told["preview"_L1]; !preview.isUndefined()) {
        setPreview(parsePart(preview.toObject()).value_or(ScreenPart()));
    }
    if (const QJsonValue value = told["offer"_L1]; !value.isUndefined()) {
        const QJsonObject offer = value.toObject();
        const auto part = parsePart(offer);
        const QVariantList place = offer["place"_L1].toArray().toVariantList();
        const QVariantList rest = offer["rest"_L1].toArray().toVariantList();
        const QStringList windows = offer["windows"_L1].toVariant().toStringList();
        if (part && isPlace(place) && !windows.isEmpty()) {
            setOffer(*part, windows, place, rest);
        } else {
            dismiss();
        }
    }
}

void WindowPlaces::order(const QJsonObject &order)
{
    // Nobody wants windows to move minutes later, when the script comes back.
    if (m_available) {
        m_orders.append(order);
        if (m_waiting) {
            answer();
        }
    }
}

// With all the orders there are, or with none when it is time for the script to ask again.
void WindowPlaces::answer()
{
    m_renewal.stop();
    if (!m_waiting) {
        return;
    }
    const QString orders = QString::fromUtf8(QJsonDocument(m_orders).toJson(QJsonDocument::Compact));
    ownBus().send(m_waiting->createReply(orders));
    m_waiting.reset();
    m_orders = {};
    m_absence.start();
}

void WindowPlaces::tellPreferences()
{
    const Desktop &now = m_settings.desktop();
    // The bar and the dock may take another part of the screen.
    const bool refit = now.arrangement != m_told.arrangement;
    if (refit || now.windowsSnap != m_told.windowsSnap || now.windowsSuggest != m_told.windowsSuggest ||
        now.windowsMaximize != m_told.windowsMaximize) {
        m_told = now;
        order(preferences(refit));
    }
}

QJsonObject WindowPlaces::preferences(bool refit) const
{
    return {{"preferences"_L1, QJsonObject{{"gap"_L1, m_told.arrangement.gap},
                                           {"snaps"_L1, m_told.windowsSnap},
                                           {"suggests"_L1, m_told.windowsSuggest},
                                           {"opensMaximized"_L1, m_told.windowsMaximize},
                                           {"refit"_L1, refit}}}};
}

void WindowPlaces::ShowMenu(const QString &window, double x, double y)
{
    if (isFromCompositor()) {
        Q_EMIT menuRequested(window, {x, y});
    }
}

void WindowPlaces::ShowLayouts(const QString &window, double x, double y, bool keyboard)
{
    if (isFromCompositor()) {
        Q_EMIT layoutsRequested(window, {x, y}, keyboard);
    }
}

void WindowPlaces::LeaveLayouts()
{
    if (isFromCompositor()) {
        Q_EMIT layoutsLeft();
    }
}

bool WindowPlaces::isFromCompositor() const
{
    if (!calledFromDBus()) {
        return false;
    }
    if (connection().interface()->serviceOwner(u"org.kde.KWin"_s).value() == message().service()) {
        return true;
    }
    sendErrorReply(QDBusError::AccessDenied, u"Only the compositor may call this"_s);
    return false;
}

void WindowPlaces::setAvailable(bool available)
{
    if (available != m_available) {
        m_available = available;
        Q_EMIT availableChanged();
    }
}

void WindowPlaces::setPreview(const ScreenPart &preview)
{
    if (preview != m_preview) {
        m_preview = preview;
        Q_EMIT previewChanged();
    }
}

void WindowPlaces::setOffer(const ScreenPart &offer, const QStringList &windows, const QVariantList &place,
                            const QVariantList &rest)
{
    if (offer != m_offer || windows != m_offeredWindows) {
        m_offer = offer;
        m_offeredWindows = windows;
        m_offeredPlace = place;
        m_offeredRest = rest;
        Q_EMIT offerChanged();
    }
}
} // namespace Orla
