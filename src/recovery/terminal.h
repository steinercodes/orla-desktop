#pragma once

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// The terminal that this computer has, to repair the installation. It is found by the names of the programs and not by
// their desktop entries, because what reads those may be what is missing.
class Terminal : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool available READ isAvailable CONSTANT)

public:
    explicit Terminal(QObject *parent = nullptr);

    [[nodiscard]] bool isAvailable() const
    {
        return !m_program.isEmpty();
    }
    // It goes on after this program.
    Q_INVOKABLE void open() const;

private:
    QString m_program;
};
} // namespace Orla
