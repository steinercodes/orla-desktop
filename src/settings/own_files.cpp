#include "own_files.h"

#include <QCoreApplication>
#include <QDir>
#include <QQmlEngine>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
// Where all of Orla is, from a program of the person or from one that only Orla starts.
QString ownFile(QLatin1StringView path)
{
    const QString place = QCoreApplication::applicationDirPath();
    return QDir::cleanPath(place + (place.endsWith("/lib/orla"_L1) ? "/../../"_L1 : "/../"_L1) + path);
}
} // namespace

void findOwnModules(QQmlEngine &engine)
{
    const QString modules = ownFile("qml"_L1);
    if (QDir(modules + "/Orla"_L1).exists()) {
        engine.addImportPath(modules);
    }
}

QString helperProgram(const QString &name)
{
    return ownFile("lib/orla/"_L1) + u'/' + name;
}
} // namespace Orla
