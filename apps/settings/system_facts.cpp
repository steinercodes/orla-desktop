#include "system_facts.h"

#include <QGuiApplication>
#include <QScreen>
#include <QSet>
#include <QSysInfo>

#include <unistd.h>

using namespace Qt::StringLiterals;

namespace Orla
{
SystemFacts::SystemFacts(QObject *parent) : QObject(parent)
{
    const auto follow = [this](const QScreen *screen) {
        connect(screen, &QScreen::geometryChanged, this, &SystemFacts::screensChanged);
        connect(screen, &QScreen::physicalDotsPerInchChanged, this, &SystemFacts::screensChanged);
        Q_EMIT screensChanged();
    };
    connect(qGuiApp, &QGuiApplication::screenAdded, this, follow);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, &SystemFacts::screensChanged);
    const QList<QScreen *> screens = QGuiApplication::screens();
    std::ranges::for_each(screens, follow);
}

QString SystemFacts::version()
{
    return QStringLiteral(ORLA_VERSION);
}

QString SystemFacts::homepage()
{
    return QStringLiteral(ORLA_HOMEPAGE);
}

QString SystemFacts::creator()
{
    return u"Steiner"_s;
}

QString SystemFacts::product()
{
    return QSysInfo::prettyProductName();
}

QString SystemFacts::processors()
{
    return QString::number(sysconf(_SC_NPROCESSORS_ONLN));
}

QString SystemFacts::screens()
{
    QStringList result;
    const QList<QScreen *> screens = QGuiApplication::screens();
    for (const QScreen *screen : screens) {
        const QSize size = (QSizeF(screen->size()) * screen->devicePixelRatio()).toSize();
        result.append(u"%1 × %2"_s.arg(size.width()).arg(size.height()));
    }
    return result.join(u", "_s);
}
} // namespace Orla
