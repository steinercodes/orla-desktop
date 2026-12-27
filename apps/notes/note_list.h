#pragma once

#include "item_model.h"

#include <KDirWatch>

#include <QDateTime>
#include <QObject>
#include <QTimer>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

#include <thread>

namespace Orla
{
// A document, as the list tells it.
struct NoteEntry {
    Q_GADGET
    QML_VALUE_TYPE(noteEntry)
    Q_PROPERTY(QUrl url MEMBER url)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString title MEMBER title)
    Q_PROPERTY(QString detail MEMBER detail)

public:
    QString id{}; // Its path.
    QUrl url{};
    QString name{};
    QString title{};  // Its name, without the ending that says that it is a text.
    QString detail{}; // The first line that is not the title. Empty when there is none.
    QDateTime modified{};
    qint64 size = 0;

    bool operator==(const NoteEntry &) const = default;
};

// The texts that this person has, the last one that changed first: those of the documents and of the desktop, and the
// one that is open, wherever it is. Files of programs are not for this list, so folders of projects are left out.
class NoteList : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // In the name or in the text, without accents or capital letters. Empty for all of them.
    Q_PROPERTY(QString wanted READ wanted WRITE setWanted NOTIFY wantedChanged)
    Q_PROPERTY(QUrl current READ current WRITE setCurrent NOTIFY currentChanged)
    // Each row is a NoteEntry, as "entry".
    Q_PROPERTY(QAbstractItemModel *rows READ rows CONSTANT)
    Q_PROPERTY(int count READ count NOTIFY listed)
    // Before the first look, nobody knows whether there are any.
    Q_PROPERTY(bool ready READ isReady NOTIFY listed)

public:
    explicit NoteList(QObject *parent = nullptr);
    ~NoteList() override;
    Q_DISABLE_COPY_MOVE(NoteList)

    // How many of them the list has, and how deep in the folders they are.
    static constexpr int most = 200;
    static constexpr int depth = 3;

    [[nodiscard]] QString wanted() const
    {
        return m_wanted;
    }
    void setWanted(const QString &wanted);
    [[nodiscard]] QUrl current() const
    {
        return m_current;
    }
    void setCurrent(const QUrl &current);
    [[nodiscard]] int count() const
    {
        return m_rows.rowCount();
    }
    [[nodiscard]] QAbstractItemModel *rows()
    {
        return &m_rows;
    }
    [[nodiscard]] bool isReady() const
    {
        return m_isReady;
    }

    // Again. It also happens by itself when something changes in these folders.
    Q_INVOKABLE void look();
    Q_INVOKABLE [[nodiscard]] Orla::NoteEntry entry(int row) const;
    // The row of this file, or -1.
    Q_INVOKABLE [[nodiscard]] int rowOf(const QUrl &file) const;

    [[nodiscard]] static bool isNote(const QString &name);
    // The line under the title, from how a text begins.
    [[nodiscard]] static QString detailOf(const QString &title, const QString &beginning);

Q_SIGNALS:
    void wantedChanged();
    void currentChanged();
    void listed();

private:
    void watch(const QStringList &folders);

    ItemModel<NoteEntry> m_rows;
    QString m_wanted;
    QUrl m_current;
    bool m_isReady = false;
    int m_round = 0; // What another one still sends does not count.
    QTimer m_soon;
    KDirWatch m_watch;
    QStringList m_watched;
    std::jthread m_work;
};
} // namespace Orla
