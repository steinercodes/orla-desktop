#include "brightness.h"

#include <KScreen/ConfigMonitor>
#include <KScreen/GetConfigOperation>
#include <KScreen/Output>
#include <KScreen/SetConfigOperation>

#include <QLoggingCategory>

#include <algorithm>

using namespace Qt::StringLiterals;

Q_DECLARE_LOGGING_CATEGORY(lcLight)

namespace Orla
{
ScreenAccess ScreenAccess::ofCompositor()
{
    return {.read =
                [](QObject *context, const auto &answer) {
                    // Inside of this program, and not in a service of Plasma. Only libkscreen has to know, and not the
                    // programs that this one opens.
                    qputenv("KSCREEN_BACKEND_INPROCESS", "1");
                    auto *operation = new KScreen::GetConfigOperation;
                    QObject::connect(operation, &KScreen::ConfigOperation::finished, context,
                                     [answer](KScreen::ConfigOperation *finished) {
                                         qunsetenv("KSCREEN_BACKEND_INPROCESS");
                                         answer(static_cast<KScreen::GetConfigOperation *>(finished)->config(),
                                                finished->hasError() ? finished->errorString() : QString());
                                     });
                },
            .write =
                [](QObject *context, const KScreen::ConfigPtr &config, const auto &answer) {
                    auto *operation = new KScreen::SetConfigOperation(config);
                    QObject::connect(operation, &KScreen::ConfigOperation::finished, context,
                                     [answer](KScreen::ConfigOperation *finished) {
                                         answer(finished->hasError() ? finished->errorString() : QString());
                                     });
                }};
}

Brightness::Brightness(QObject *parent, ScreenAccess access) : QObject(parent), m_access(std::move(access))
{
    connect(KScreen::ConfigMonitor::instance(), &KScreen::ConfigMonitor::configurationChanged, this, &Brightness::show);
    m_access.read(this, [this](const KScreen::ConfigPtr &config, const QString &error) {
        if (!config || !error.isEmpty()) {
            qCWarning(lcLight) << "No brightness:" << error;
            return;
        }
        take(config);
    });
}

void Brightness::take(const KScreen::ConfigPtr &config)
{
    m_config = config;
    KScreen::ConfigMonitor::instance()->addConfig(config);
    show();
}

void Brightness::show()
{
    QList<ScreenLight> lights;
    const KScreen::OutputList outputs = m_config ? m_config->outputs() : KScreen::OutputList();
    for (const KScreen::OutputPtr &output : outputs) {
        if (output->isEnabled() && (output->capabilities() & KScreen::Output::Capability::BrightnessControl)) {
            lights.append({.id = output->name(),
                           .name = output->model().isEmpty() ? output->name() : output->model(),
                           .percent = m_wanted.value(output->name(), qRound(output->brightness() * 100))});
        }
    }
    // In the order of the settings of each monitor, and not in that of the numbers that the compositor gives them.
    std::ranges::sort(lights, {}, &ScreenLight::id);
    const QList<ScreenLight> all = lights;
    for (ScreenLight &light : lights) {
        if (std::ranges::count(all, light.name, &ScreenLight::name) > 1) {
            light.name = u"%1 (%2)"_s.arg(light.name, light.id);
        }
    }
    if (lights != m_screens.items()) {
        m_screens.setItems(lights);
        Q_EMIT changed();
    }
}

int Brightness::of(const QString &screen) const
{
    const auto found = std::ranges::find(m_screens.items(), screen, &ScreenLight::id);
    return found == m_screens.items().end() ? -1 : found->percent;
}

QString Brightness::nearest(const QString &screen) const
{
    const QList<ScreenLight> &all = m_screens.items();
    return of(screen) >= 0 ? screen : all.isEmpty() ? QString() : all.first().id;
}

void Brightness::set(const QString &screen, int percent)
{
    if (of(screen) < 0) {
        return;
    }
    m_wanted.insert(screen, std::clamp(percent, least, 100));
    show();
    send();
}

void Brightness::send()
{
    if (m_sending || m_wanted.isEmpty()) {
        return;
    }
    m_sending = true;
    const QHash<QString, int> sent = m_wanted;
    const KScreen::OutputList outputs = m_config->outputs();
    for (const KScreen::OutputPtr &output : outputs) {
        if (const auto percent = sent.constFind(output->name()); percent != sent.cend()) {
            output->setBrightness(*percent / 100.0);
        }
    }
    m_access.write(this, m_config, [this, sent](const QString &error) {
        m_sending = false;
        if (!error.isEmpty()) {
            qCWarning(lcLight) << "The brightness did not change:" << error;
        }
        m_wanted.removeIf([&sent](const auto &wanted) { return sent.value(wanted.key(), -1) == wanted.value(); });
        show();
        send();
    });
}
} // namespace Orla
