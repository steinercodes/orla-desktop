#include "service_entries.h"

#include <KService>

using namespace Qt::StringLiterals;

namespace orla::proof {

QList<DesktopEntry> installedEntries()
{
    QList<DesktopEntry> entries;
    const KService::List services = KService::allServices();
    entries.reserve(services.size());
    for (const KService::Ptr &service : services) {
        entries.append({
            .id = service->storageId(),
            .name = service->name(),
            .startupWmClass = service->property<QString>(u"StartupWMClass"_s),
        });
    }
    return entries;
}

} // namespace orla::proof
