#pragma once

#include "app_catalog.h"
#include "autostart.h"

#include <QObject>
#include <QQuickWindow>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
class DesktopSettings;

// An installed application, as the rows of the settings show it.
struct Program {
    Q_GADGET
    QML_VALUE_TYPE(program)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString application MEMBER application)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString description MEMBER description)
    Q_PROPERTY(QString icon MEMBER icon)
    Q_PROPERTY(bool ownIcon MEMBER ownIcon)

public:
    QString id;          // In the preferences: like "application", or the place "browser" or "terminal".
    QString application; // Of its desktop entry.
    QString name;
    QString description;
    QString icon;
    bool ownIcon = false;

    bool operator==(const Program &) const = default;
};

// The installed applications: which ones take the places of the design, and which ones open with the session.
class ProgramList : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Programs)
    QML_SINGLETON
    // First the ones that were in the dock when this list was made, in that order, and then the others by name.
    Q_PROPERTY(QList<Orla::Program> list READ list NOTIFY changed)
    Q_PROPERTY(QList<Orla::Program> browsers READ browsers NOTIFY changed)
    Q_PROPERTY(QList<Orla::Program> terminals READ terminals NOTIFY changed)
    Q_PROPERTY(QString browser READ browser WRITE setBrowser NOTIFY changed)
    Q_PROPERTY(QString terminal READ terminal WRITE setTerminal NOTIFY changed)
    // Outside of a session of Orla there is no file for its choice of a browser.
    Q_PROPERTY(bool inOrla READ isInOrla CONSTANT)
    // Those that open with the session, by "application".
    Q_PROPERTY(QStringList atStart READ atStart NOTIFY atStartChanged)

public:
    ProgramList(DesktopSettings &settings, Autostart autostart, QObject *parent = nullptr);
    static ProgramList *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] QList<Program> list() const
    {
        return m_list;
    }
    [[nodiscard]] QList<Program> browsers() const;
    [[nodiscard]] QList<Program> terminals() const;
    [[nodiscard]] QString browser() const
    {
        return m_catalog.browser();
    }
    [[nodiscard]] QString terminal() const
    {
        return m_catalog.terminal();
    }
    [[nodiscard]] static bool isInOrla();
    // The one that a program is, by its desktop entry or by its name. Without an id when nothing is known.
    [[nodiscard]] Program find(const QString &entry, const QString &name) const;
    [[nodiscard]] QStringList atStart() const
    {
        return m_atStart;
    }

    void setBrowser(const QString &application);
    void setTerminal(const QString &application);
    Q_INVOKABLE void setAtStart(const QString &application, bool opens);
    Q_INVOKABLE void open(const QString &application, QQuickWindow *from);
    // In the browser that the person chose.
    Q_INVOKABLE void openAddress(const QString &address, QQuickWindow *from);
    // In the application that shows folders.
    Q_INVOKABLE void openFolder(const QString &folder, QQuickWindow *from);

Q_SIGNALS:
    void changed();
    void atStartChanged();
    // Something was not done, with the text for the person.
    void failed(const QString &reason);

private:
    void update();
    void start(const QString &application, const QStringList &arguments, QQuickWindow *from);
    [[nodiscard]] Program describe(const Application &application) const;
    [[nodiscard]] QList<Program> among(const QStringList &applications, const QString &chosen) const;

    DesktopSettings &m_settings;
    AppCatalog m_catalog;
    Autostart m_autostart;
    QList<Program> m_list;
    QStringList m_atStart;
};
} // namespace Orla
