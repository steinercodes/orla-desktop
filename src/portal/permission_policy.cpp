#include "permission_policy.h"

#include "permission_store.h"

#include <QCoreApplication>

using namespace Qt::StringLiterals;

namespace Orla
{
void askUnidentifiedProgramsEveryTime(const std::function<void()> &done)
{
    const QString table = u"screenshot"_s;
    const QString unidentified = u""_s;
    auto *store = new PermissionStore(QDBusConnection::sessionBus(), qApp);
    const auto finish = [store, done] {
        store->deleteLater();
        done();
    };
    store->read(table, table, [store, table, unidentified, finish](const StoredPermissions &stored, bool reachable) {
        if (reachable && !stored.contains(unidentified)) {
            store->write(table, table, unidentified, {u"ask"_s}, finish);
        } else {
            finish();
        }
    });
}
} // namespace Orla
