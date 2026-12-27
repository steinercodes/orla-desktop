#include "process.h"

#include <KDesktopFile>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr qint64 most = 65536;
constexpr qsizetype mostPrograms = 3;

QByteArray read(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.read(most) : QByteArray();
}
} // namespace

// "app-LAUNCHER-NAME-NUMBER.scope" or "app-LAUNCHER-NAME@NUMBER.service", of the desktop rules for systemd.
QString entryOfGroup(const QByteArray &group)
{
    static const QRegularExpression unit(uR"(/app-(?:[^/@]*?-)??([^/@-]+)(?:-[0-9]+\.scope|(?:@[^/]*)?\.service)$)"_s);
    const QString place = QString::fromUtf8(group.trimmed().split('\n').constFirst());
    QString name = unit.match(place).captured(1);
    // What systemd does with a letter that has a meaning for it.
    static const QRegularExpression escaped(uR"(\\x([0-9a-f]{2}))"_s);
    for (auto match = escaped.match(name); match.hasMatch(); match = escaped.match(name)) {
        name.replace(match.capturedStart(), match.capturedLength(), QChar(match.captured(1).toUShort(nullptr, 16)));
    }
    return name;
}
Process processOf(qint64 pid)
{
    const QString place = u"/proc/%1/"_s.arg(pid);
    const QString file = QFileInfo(QFile::symLinkTarget(place + "exe"_L1)).fileName();
    static const QRegularExpression interpreter(uR"(^(python|perl|ruby|node|bash|sh|gjs|electron)[0-9.]*$)"_s);
    QString program = file;
    if (interpreter.match(file).hasMatch()) {
        const QList<QByteArray> words = read(place + "cmdline"_L1).split('\0');
        const auto script = std::ranges::find_if(words.begin() + 1, words.end(), [](const QByteArray &word) {
            return !word.isEmpty() && !word.startsWith('-');
        });
        if (script != words.end()) {
            program = QFileInfo(QFile::decodeName(*script)).fileName();
        }
    }
    if (program.isEmpty()) {
        // The file of a program of somebody else is not readable.
        program = QString::fromUtf8(read(place + "comm"_L1)).trimmed();
    }
    return {.entry = entryOfGroup(read(place + "cgroup"_L1)), .program = program};
}

QString nameOf(const Process &process)
{
    const QString file = process.entry.isEmpty() ? QString()
                                                 : QStandardPaths::locate(QStandardPaths::ApplicationsLocation,
                                                                          process.entry + ".desktop"_L1);
    const QString name = file.isEmpty() ? QString() : KDesktopFile(file).readName();
    return name.isEmpty() ? process.program : name;
}

QStringList programsIn(const QString &folder)
{
    QStringList found;
    if (folder.isEmpty()) {
        return found;
    }
    const auto isInside = [&folder](const QString &link) {
        const QString place = QFile::symLinkTarget(link);
        return place == folder || place.startsWith(folder + u'/');
    };
    const QStringList processes = QDir(u"/proc"_s).entryList({u"[1-9]*"_s}, QDir::Dirs);
    for (const QString &process : processes) {
        const QString place = "/proc/"_L1 + process + u'/';
        bool uses = isInside(place + "cwd"_L1) || isInside(place + "exe"_L1);
        if (!uses) {
            const QStringList files =
                QDir(place + "fd"_L1).entryList(QDir::Files | QDir::System | QDir::Dirs | QDir::NoDotAndDotDot);
            uses = std::ranges::any_of(files, [&](const QString &file) { return isInside(place + "fd/"_L1 + file); });
        }
        const QString name = uses ? nameOf(processOf(process.toLongLong())) : QString();
        if (!name.isEmpty() && !found.contains(name) && found.size() < mostPrograms) {
            found.append(name);
        }
    }
    return found;
}
} // namespace Orla
