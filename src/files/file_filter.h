#pragma once

#include <QObject>
#include <QStringList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Which files another program takes, in the words of the portals: names such as "*.png" and types such as "image/*".
// Without any of them, all.
struct FileFilter {
    Q_GADGET
    QML_VALUE_TYPE(fileFilter)
    QML_STRUCTURED_VALUE
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QStringList patterns MEMBER patterns)
    Q_PROPERTY(QStringList types MEMBER types)

    // Every file, as the "All files" of many programs.
    Q_PROPERTY(bool all READ takesAll)

public:
    QString name{};
    QStringList patterns{};
    QStringList types{};

    // By the name alone: nothing is opened.
    Q_INVOKABLE [[nodiscard]] bool takes(const QString &fileName) const;
    [[nodiscard]] bool takesAll() const;
    // For a person: its own name, or what it takes.
    [[nodiscard]] QString text() const;

    bool operator==(const FileFilter &) const = default;
};
} // namespace Orla
