#pragma once

#include <QDir>
#include <QFile>
#include <QHash>

// Tells the programs of a test about some types of files, because those of the computer are not in its directories.
// This is what update-mime-database would leave: Qt reads the package, and KService one file for each type.
inline bool writeFileTypes(const QString &dataHome, const QHash<QByteArray, QByteArray> &types)
{
    const auto write = [&dataHome](const QString &name, const QByteArray &content) {
        QFile file(dataHome + QStringLiteral("/mime/") + name);
        return QDir().mkpath(file.fileName().section(u'/', 0, -2)) && file.open(QIODevice::WriteOnly) &&
               file.write(content) == content.size();
    };
    const QByteArray standard = R"(xmlns="http://www.freedesktop.org/standards/shared-mime-info")";
    QByteArray all;
    for (const auto &[type, ending] : types.asKeyValueRange()) {
        const QByteArray glob = ending.isEmpty() ? QByteArray() : "<glob pattern=\"*." + ending + "\"/>";
        const QByteArray content = "type=\"" + type + "\"><comment>" + type + "</comment>" + glob + "</mime-type>";
        all += "<mime-type " + content;
        if (!write(QString::fromLatin1(type) + QStringLiteral(".xml"), "<mime-type " + standard + ' ' + content)) {
            return false;
        }
    }
    return write(QStringLiteral("packages/orla-test.xml"), "<mime-info " + standard + '>' + all + "</mime-info>");
}
