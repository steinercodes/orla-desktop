#include "activation_token.h"

#include <KWaylandExtras>

#include <QFuture>
#include <QWindow>

using namespace Qt::StringLiterals;

namespace Orla
{
void whenActivationToken(QWindow *from, const QString &application, QObject *context,
                         const std::function<void(const QString &)> &work)
{
    if (!from) {
        work({});
        return;
    }
    const QString id = application.endsWith(".desktop"_L1) ? application.chopped(8) : application;
    KWaylandExtras::xdgActivationToken(from, id).then(context, work).onCanceled(context, [work] { work({}); });
}
} // namespace Orla
