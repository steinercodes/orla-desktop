#pragma once

#include "file_entry.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// How the design writes what a list of files tells.
class FileTexts : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    // "Hoje, 09:41", "Ontem, 18:02" or "3 de mar. de 2026".
    Q_INVOKABLE [[nodiscard]] QString date(const QDateTime &moment, bool hours24 = true) const;
    Q_INVOKABLE [[nodiscard]] static QString size(qint64 bytes);
    Q_INVOKABLE [[nodiscard]] static QString items(int count);
    // When a file was made, or nothing when its file system does not tell it.
    Q_INVOKABLE [[nodiscard]] static QDateTime created(const QString &path);
    // Without the last part of the name, which tells the type, as a person changes it.
    Q_INVOKABLE [[nodiscard]] static int lengthOfBase(const QString &name);
    // Its end tells a type that the system knows. "Reunião 12.03" has none.
    Q_INVOKABLE [[nodiscard]] static bool hasType(const QString &name);

    // For the tests.
    void setNow(const QDateTime &now)
    {
        m_now = now;
    }

private:
    QDateTime m_now;
};

// A name that a person wrote, as a file can have it. Empty when nothing is left of it.
[[nodiscard]] QString cleanFileName(const QString &name);
// The parts of a name: what a number goes after, and what tells the type.
struct NameParts {
    QString base;
    QString suffix;
};
[[nodiscard]] NameParts partsOfName(const QString &name, bool isFolder);

// "Nota.txt", "Nota 2.txt", "Nota 3.txt": the first one that nobody has. "isTaken" gets each name.
template <typename Test>
[[nodiscard]] QString freeName(const QString &name, bool isFolder, const Test &isTaken)
{
    if (!isTaken(name)) {
        return name;
    }
    const auto [base, suffix] = partsOfName(name, isFolder);
    for (int number = 2;; ++number) {
        const QString other = base + QLatin1Char(' ') + QString::number(number) + suffix;
        if (!isTaken(other)) {
            return other;
        }
    }
}
} // namespace Orla
