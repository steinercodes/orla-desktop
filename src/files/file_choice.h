#pragma once

#include "file_entry.h"
#include "file_filter.h"

#include <QObject>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Something more that a program wants to know with the files, such as how a text is written. Without values it is a
// mark, whose value is "true" or "false".
struct FileOption {
    Q_GADGET
    QML_VALUE_TYPE(fileOption)
    QML_STRUCTURED_VALUE
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString label MEMBER label)
    Q_PROPERTY(QStringList values MEMBER values)
    Q_PROPERTY(QStringList labels MEMBER labels)
    Q_PROPERTY(QString value MEMBER value)

public:
    QString id{};
    QString label{};
    QStringList values{};
    QStringList labels{};
    QString value{};

    bool operator==(const FileOption &) const = default;
};

// What a program asks for.
struct FileRequest {
    Q_GADGET
    QML_VALUE_TYPE(fileRequest)
    QML_STRUCTURED_VALUE
    Q_PROPERTY(QString kind MEMBER kind)
    Q_PROPERTY(bool several MEMBER several)
    Q_PROPERTY(QString title MEMBER title)
    Q_PROPERTY(QString acceptText MEMBER acceptText)
    Q_PROPERTY(QList<Orla::FileFilter> filters MEMBER filters)
    Q_PROPERTY(int filter MEMBER filter)
    Q_PROPERTY(QList<Orla::FileOption> options MEMBER options)
    Q_PROPERTY(QUrl folder MEMBER folder)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QStringList names MEMBER names)

public:
    // "file", "folder", "save" for one with a name, or "saveIn" for a folder where some with their own names go.
    QString kind = QStringLiteral("file");
    bool several = false;
    QString title{}; // Of the window: who asks, and for what.
    QString acceptText{};
    QList<FileFilter> filters{};
    int filter = 0;
    QList<FileOption> options{};
    QUrl folder{};
    QString name{};
    QStringList names{}; // Those of "saveIn".

    bool operator==(const FileRequest &) const = default;
};

// The choice of files for a program: what the person has chosen until now, and whether that is an answer. It writes
// nothing. The window shows the folders.
class FileChoice : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(Orla::FileRequest request READ request WRITE setRequest NOTIFY requestChanged)
    Q_PROPERTY(QList<Orla::FileOption> options READ options NOTIFY optionsChanged)
    // What the names of the filters are, and which one is used.
    Q_PROPERTY(QStringList filterNames READ filterNames NOTIFY requestChanged)
    Q_PROPERTY(int filterIndex READ filterIndex WRITE setFilterIndex NOTIFY filterChanged)
    Q_PROPERTY(Orla::FileFilter filter READ filter NOTIFY filterChanged)
    // Of the window: where it is, and what is selected there.
    Q_PROPERTY(QUrl folder READ folder WRITE setFolder NOTIFY changed)
    Q_PROPERTY(QList<Orla::FileEntry> selection READ selection WRITE setSelection NOTIFY changed)
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY changed)
    // Whether accept() does something, and whether that is only to go into the folder that is selected.
    Q_PROPERTY(bool ready READ isReady NOTIFY changed)
    Q_PROPERTY(bool enters READ enters NOTIFY changed)
    // The person cannot write in this folder, and has to.
    Q_PROPERTY(bool closed READ isClosed NOTIFY changed)

public:
    using QObject::QObject;

    [[nodiscard]] const FileRequest &request() const
    {
        return m_request;
    }
    void setRequest(const FileRequest &request);
    [[nodiscard]] QList<FileOption> options() const
    {
        return m_request.options;
    }
    [[nodiscard]] QStringList filterNames() const;
    [[nodiscard]] int filterIndex() const
    {
        return m_request.filter;
    }
    void setFilterIndex(int index);
    [[nodiscard]] FileFilter filter() const
    {
        return m_request.filters.value(m_request.filter);
    }
    [[nodiscard]] QUrl folder() const
    {
        return m_folder;
    }
    void setFolder(const QUrl &folder);
    [[nodiscard]] QList<FileEntry> selection() const
    {
        return m_selection;
    }
    void setSelection(const QList<FileEntry> &selection);
    [[nodiscard]] QString name() const
    {
        return m_name;
    }
    void setName(const QString &name);
    [[nodiscard]] bool isReady() const;
    [[nodiscard]] bool enters() const;
    [[nodiscard]] bool isClosed() const;

    Q_INVOKABLE void setOption(int index, const QString &value);
    // Goes into the folder that is selected, asks whether to replace a file, or ends the choice.
    Q_INVOKABLE void accept();
    // After replacing(), when the person said yes.
    Q_INVOKABLE void replace();
    Q_INVOKABLE void cancel();

Q_SIGNALS:
    void requestChanged();
    void optionsChanged();
    void filterChanged();
    void changed();
    void entered(const QUrl &folder);
    void replacing(const QString &name);
    void chosen(const QList<QUrl> &files);
    void canceled();

private:
    [[nodiscard]] bool saves() const;
    [[nodiscard]] bool isPlace(const QUrl &folder) const; // Where files can be.
    [[nodiscard]] QUrl inFolder(const QString &name) const;
    void finish(const QList<QUrl> &files);

    FileRequest m_request;
    QUrl m_folder;
    QList<FileEntry> m_selection;
    QString m_name;
    bool m_isOver = false;
};
} // namespace Orla
