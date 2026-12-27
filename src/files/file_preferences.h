#pragma once

#include "stored_values.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// How the files are shown and opened.
struct FileValues {
    QString view = QStringLiteral("grid"); // Or "list".
    QString sorting = QStringLiteral("name");
    bool info = true;      // The panel beside the list.
    bool recents = true;   // The last changes, in the first page.
    bool oneClick = false; // Opens, instead of two.
    bool hidden = false;   // Shows them.

    bool operator==(const FileValues &) const = default;
    [[nodiscard]] static FileValues read(const KConfigGroup &group);
    [[nodiscard]] Entries entries() const;
    [[nodiscard]] bool isValid() const;
};

class FilePreferences : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString view READ view WRITE setView NOTIFY changed)
    Q_PROPERTY(QString sorting READ sorting WRITE setSorting NOTIFY changed)
    Q_PROPERTY(bool info READ showsInfo WRITE setInfo NOTIFY changed)
    Q_PROPERTY(bool recents READ showsRecents WRITE setRecents NOTIFY changed)
    Q_PROPERTY(bool oneClick READ opensWithOneClick WRITE setOneClick NOTIFY changed)
    Q_PROPERTY(bool hidden READ showsHidden WRITE setHidden NOTIFY changed)

public:
    explicit FilePreferences(const KSharedConfig::Ptr &config, QObject *parent = nullptr);
    static FilePreferences *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] QString view() const
    {
        return m_stored.values().view;
    }
    void setView(const QString &view);
    [[nodiscard]] QString sorting() const
    {
        return m_stored.values().sorting;
    }
    void setSorting(const QString &sorting);
    [[nodiscard]] bool showsInfo() const
    {
        return m_stored.values().info;
    }
    void setInfo(bool shows);
    [[nodiscard]] bool showsRecents() const
    {
        return m_stored.values().recents;
    }
    void setRecents(bool shows);
    [[nodiscard]] bool opensWithOneClick() const
    {
        return m_stored.values().oneClick;
    }
    void setOneClick(bool opens);
    [[nodiscard]] bool showsHidden() const
    {
        return m_stored.values().hidden;
    }
    void setHidden(bool shows);

Q_SIGNALS:
    void changed();
    void saveFailed();

private:
    template <typename Value>
    void store(Value FileValues::*member, const Value &value);

    StoredValues<FileValues> m_stored;
    KConfigWatcher::Ptr m_watcher;
};
} // namespace Orla
