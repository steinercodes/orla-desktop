#pragma once

#include <QObject>
#include <QQuickWindow>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>

namespace orla::proof {

// Puts a window on a named output before it is first shown.
class OutputPlacement : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickWindow *window MEMBER m_window NOTIFY changed REQUIRED)
    Q_PROPERTY(QString output MEMBER m_output NOTIFY changed REQUIRED)

public:
    explicit OutputPlacement(QObject *parent = nullptr);

Q_SIGNALS:
    void changed();

private:
    void apply();

    QQuickWindow *m_window = nullptr;
    QString m_output;
};

} // namespace orla::proof
