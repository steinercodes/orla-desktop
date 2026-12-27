#pragma once

#include "appearance.h"
#include "theme_hours.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// The stored appearance, the same in every open program of Orla: a change saved by one reaches the others. The file is
// "orlarc" in the configuration directory of the person, and never one of KDE or GNOME.
class AppearanceSettings : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Appearance)
    QML_SINGLETON

    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY changed)
    // What the theme is now. Writing it chooses the light or the dark one.
    Q_PROPERTY(bool dark READ dark WRITE setDark NOTIFY changed)
    Q_PROPERTY(QString accent READ accent WRITE setAccent NOTIFY changed)
    Q_PROPERTY(QColor customAccent READ customAccent WRITE setCustomAccent NOTIFY changed)
    Q_PROPERTY(QString font READ font WRITE setFont NOTIFY changed)
    Q_PROPERTY(int glass READ glass WRITE setGlass NOTIFY changed)
    Q_PROPERTY(int textScale READ textScale WRITE setTextScale NOTIFY changed)
    Q_PROPERTY(int windowRadius READ windowRadius WRITE setWindowRadius NOTIFY changed)
    Q_PROPERTY(bool motion READ motion WRITE setMotion NOTIFY changed)
    Q_PROPERTY(bool highContrast READ highContrast WRITE setHighContrast NOTIFY changed)
    Q_PROPERTY(bool strongFocus READ strongFocus WRITE setStrongFocus NOTIFY changed)
    Q_PROPERTY(bool bigPointer READ bigPointer WRITE setBigPointer NOTIFY changed)
    Q_PROPERTY(bool powerSaving READ powerSaving WRITE setPowerSaving NOTIFY changed)

public:
    explicit AppearanceSettings(const KSharedConfig::Ptr &config, QObject *parent = nullptr);
    static AppearanceSettings *create(QQmlEngine *engine, QJSEngine *);
    [[nodiscard]] static KSharedConfig::Ptr openConfig();

    [[nodiscard]] const Appearance &appearance() const
    {
        return m_stored.values();
    }

    [[nodiscard]] QString theme() const
    {
        return m_stored.values().theme;
    }
    [[nodiscard]] bool dark() const
    {
        return m_hours.isDark();
    }
    [[nodiscard]] QString accent() const
    {
        return m_stored.values().accent;
    }
    [[nodiscard]] QColor customAccent() const
    {
        return m_stored.values().customAccent;
    }
    [[nodiscard]] QString font() const
    {
        return m_stored.values().font;
    }
    [[nodiscard]] int glass() const
    {
        return m_stored.values().glass;
    }
    [[nodiscard]] int textScale() const
    {
        return m_stored.values().textScale;
    }
    [[nodiscard]] int windowRadius() const
    {
        return m_stored.values().windowRadius;
    }
    [[nodiscard]] bool motion() const
    {
        return m_stored.values().motion;
    }
    [[nodiscard]] bool highContrast() const
    {
        return m_stored.values().highContrast;
    }
    [[nodiscard]] bool strongFocus() const
    {
        return m_stored.values().strongFocus;
    }
    [[nodiscard]] bool bigPointer() const
    {
        return m_stored.values().bigPointer;
    }
    [[nodiscard]] bool powerSaving() const
    {
        return m_stored.values().powerSaving;
    }

    void setTheme(const QString &value)
    {
        change(&Appearance::theme, value);
    }
    void setDark(bool value)
    {
        setTheme(value ? QStringLiteral("dark") : QStringLiteral("light"));
    }
    void setAccent(const QString &value)
    {
        change(&Appearance::accent, value);
    }
    void setCustomAccent(const QColor &value)
    {
        change(&Appearance::customAccent, value);
    }
    void setFont(const QString &value)
    {
        change(&Appearance::font, value);
    }
    void setGlass(int value)
    {
        change(&Appearance::glass, value);
    }
    void setTextScale(int value)
    {
        change(&Appearance::textScale, value);
    }
    void setWindowRadius(int value)
    {
        change(&Appearance::windowRadius, value);
    }
    void setMotion(bool value)
    {
        change(&Appearance::motion, value);
    }
    void setHighContrast(bool value)
    {
        change(&Appearance::highContrast, value);
    }
    void setStrongFocus(bool value)
    {
        change(&Appearance::strongFocus, value);
    }
    void setBigPointer(bool value)
    {
        change(&Appearance::bigPointer, value);
    }
    void setPowerSaving(bool value)
    {
        change(&Appearance::powerSaving, value);
    }

Q_SIGNALS:
    void changed();
    // The change was refused or could not be written. The properties keep what is stored.
    void saveFailed();

private:
    template <typename Value>
    void change(Value Appearance::*member, const Value &value)
    {
        Appearance next = m_stored.values();
        next.*member = value;
        save(next);
    }
    void save(const Appearance &next);
    void reload();

    StoredValues<Appearance> m_stored;
    ThemeHours m_hours;
    KConfigWatcher::Ptr m_watcher;
};
} // namespace Orla
