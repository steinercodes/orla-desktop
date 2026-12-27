#include "missing_libraries.h"

#include <QProcess>
#include <QRegularExpression>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
// One is enough to know that they do not fit.
constexpr qsizetype mostSymbols = 5;
} // namespace

QStringList missingLibraries(const QString &program)
{
    // As ldd does it: the loader of the system says what it finds, and stops there.
    QProcess loader;
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(u"LD_TRACE_LOADED_OBJECTS"_s, u"1"_s);
    // Also what a library of another version does not have anymore.
    environment.insert(u"LD_WARN"_s, u"1"_s);
    environment.insert(u"LD_BIND_NOW"_s, u"1"_s);
    loader.setProcessEnvironment(environment);
    // Where it tells about the symbols.
    loader.setProcessChannelMode(QProcess::MergedChannels);
    loader.start(program, QStringList(), QProcess::ReadOnly);
    if (!loader.waitForFinished(3000)) {
        loader.kill();
        loader.waitForFinished(1000);
        return {};
    }
    QStringList missing;
    QStringList symbols;
    const QStringList lines = QString::fromLocal8Bit(loader.readAllStandardOutput()).split(u'\n');
    for (const QString &line : lines) {
        if (line.trimmed().endsWith("=> not found"_L1)) {
            missing.append(line.trimmed().section(u' ', 0, 0));
        } else if (constexpr auto beginning = "undefined symbol: "_L1; line.startsWith(beginning)) {
            symbols.append(line.sliced(beginning.size()).section(QRegularExpression(u"[\\s,]"_s), 0, 0));
        }
    }
    missing.removeDuplicates();
    symbols.removeDuplicates();
    // Without a library, all of its symbols are missing too.
    return missing.isEmpty() ? symbols.first(std::min(symbols.size(), mostSymbols)) : missing;
}
} // namespace Orla
