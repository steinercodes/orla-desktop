#pragma once

#include <QObject>
#include <QStringList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// A path in the documents of this person where nothing is yet, with this name or one after it.
[[nodiscard]] QString pathInDocuments(const QString &name);

// The texts that were kept apart and have no file to go back to: nobody would see them again.
class NoteRescue : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    // Puts each one in the documents, and returns their names there. Before any document is open.
    Q_INVOKABLE [[nodiscard]] static QStringList rescue();
};
} // namespace Orla
