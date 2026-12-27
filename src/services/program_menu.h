#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// The menu that another program offers over the bus, one level at a time: com.canonical.dbusmenu.
class ProgramMenu : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("BackgroundPrograms has it")

public:
    static constexpr qsizetype most = 60; // Lines. More do not fit on a screen.
    static constexpr int deepest = 8;

    explicit ProgramMenu(QDBusConnection bus, QObject *parent = nullptr);

    // Each one leads to shown() or to failed(). Only the last one counts.
    void open(const QString &service, const QString &path);
    Q_INVOKABLE void enter(int line, const QString &name);
    Q_INVOKABLE void back();

    Q_INVOKABLE void choose(int line);
    // The person is not at it any more.
    Q_INVOKABLE void leave();

Q_SIGNALS:
    // Each line is { id, label, checked, disabled, inside } or { separator }. "inside" leads to another level, and
    // "name" is the one of this level, or empty for the first one.
    void shown(const QString &name, const QVariantList &lines);
    void failed();

private:
    struct Level {
        int line = 0;
        QString name{};
    };

    void ask();
    void tell(int line, const QString &event);
    [[nodiscard]] QDBusPendingCall call(const QString &method, const QVariantList &arguments, int milliseconds) const;

    QDBusConnection m_bus;
    QString m_service;
    QString m_path;
    QList<Level> m_levels;
    int m_question = 0;
};
} // namespace Orla
