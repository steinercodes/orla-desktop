#include "missing_libraries.h"

#include <QProcess>

using namespace Qt::StringLiterals;

namespace Orla
{
QStringList missingLibraries(const QString &program)
{
    // As ldd does it: the loader of the system says what it finds, and stops there.
    QProcess loader;
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(u"LD_TRACE_LOADED_OBJECTS"_s, u"1"_s);
    loader.setProcessEnvironment(environment);
    loader.setStandardErrorFile(QProcess::nullDevice());
    loader.start(program, QStringList(), QProcess::ReadOnly);
    if (!loader.waitForFinished(3000)) {
        loader.kill();
        loader.waitForFinished(1000);
        return {};
    }
    QStringList missing;
    const QStringList lines = QString::fromLocal8Bit(loader.readAllStandardOutput()).split(u'\n');
    for (const QString &line : lines) {
        if (line.trimmed().endsWith("=> not found"_L1)) {
            missing.append(line.trimmed().section(u' ', 0, 0));
        }
    }
    missing.removeDuplicates();
    return missing;
}
} // namespace Orla
