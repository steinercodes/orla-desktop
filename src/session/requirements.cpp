#include "requirements.h"

#include <QFileInfo>

using namespace Qt::StringLiterals;

namespace Orla
{
QStringList missingParts(const QString &prefix, const QString &system, Purpose purpose)
{
    QStringList programs{system + "/bin/kwin_wayland"_L1, system + "/bin/kwin_wayland_wrapper"_L1};
    QStringList files{prefix + "/share/orla/compositor/kwinrc"_L1};
    if (purpose == Purpose::Login) {
        programs += prefix + "/lib/orla/orla-login"_L1;
    } else {
        programs += {system + "/lib/kscreenlocker_greet"_L1, system + "/lib/kscreenlocker_worker"_L1,
                     prefix + "/lib/orla/orla-session"_L1, prefix + "/bin/orla-shell"_L1};
        files +=
            {prefix + "/share/orla/compositor/kscreenlockerrc"_L1, prefix + "/share/orla/compositor/plasmashellrc"_L1,
             prefix + "/share/plasma/shells/org.orla.shell/contents/lockscreen/LockScreen.qml"_L1};
    }
    QStringList missing;
    for (const QString &program : programs) {
        const QFileInfo file(program);
        if (!file.isFile() || !file.isExecutable()) {
            missing.append(program);
        }
    }
    for (const QString &file : files) {
        if (!QFileInfo(file).isFile()) {
            missing.append(file);
        }
    }
    return missing;
}
} // namespace Orla
