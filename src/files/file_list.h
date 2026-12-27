#pragma once

#include "file_entry.h"
#include "file_filter.h"

#include <QAbstractListModel>
#include <QCollator>
#include <QHash>
#include <QSet>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>

#include <cstdint>

namespace Orla
{
// Files in the order that the person chose, and which of them are selected. Folders always come first.
class FileList : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Use FolderModel, FileSearch or RecentFiles")
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(QString sorting READ sorting WRITE setSorting NOTIFY sortingChanged)
    Q_PROPERTY(bool showsHidden READ showsHidden WRITE setShowsHidden NOTIFY showsHiddenChanged)
    // For a choice: the other files are not in the list. Folders always are.
    Q_PROPERTY(Orla::FileFilter filter READ filter WRITE setFilter NOTIFY filterChanged)
    Q_PROPERTY(bool onlyFolders READ showsOnlyFolders WRITE setOnlyFolders NOTIFY filterChanged)
    // Also for a choice: folders leave the selection when files come to it, because an answer cannot have both.
    Q_PROPERTY(bool foldersAlone MEMBER m_foldersAlone NOTIFY filterChanged)
    // While the person writes a name in the list: what changes in the folder waits, because it would take the field
    // away.
    Q_PROPERTY(bool held READ isHeld WRITE setHeld NOTIFY heldChanged)
    // Something is still on its way.
    Q_PROPERTY(bool loading READ isLoading NOTIFY loadingChanged)
    Q_PROPERTY(QList<QUrl> selected READ selected NOTIFY selectionChanged)
    Q_PROPERTY(QList<Orla::FileEntry> selectedEntries READ selectedEntries NOTIFY selectionChanged)
    // How many things there are in the only folder that is selected, or -1.
    Q_PROPERTY(int selectedItems READ selectedItems NOTIFY itemsChanged)
    // The row where the keyboard is, or -1.
    Q_PROPERTY(int current READ current NOTIFY selectionChanged)

public:
    enum Role : std::uint16_t { Entry = Qt::UserRole, Selected, Current, Items };
    enum Way : std::uint8_t {
        Only,   // Nothing else stays.
        Toggle, // With Control.
        Extend  // With Shift: from where the selection began to here.
    };
    Q_ENUM(Way)

    explicit FileList(QObject *parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] int count() const
    {
        return static_cast<int>(m_rows.size());
    }
    // "name", "type", "date" with the newest first, or "size" with the largest first.
    [[nodiscard]] QString sorting() const
    {
        return m_sorting;
    }
    void setSorting(const QString &sorting);
    [[nodiscard]] bool showsHidden() const
    {
        return m_showsHidden;
    }
    void setShowsHidden(bool shows);
    [[nodiscard]] FileFilter filter() const
    {
        return m_filter;
    }
    void setFilter(const FileFilter &filter);
    [[nodiscard]] bool showsOnlyFolders() const
    {
        return m_onlyFolders;
    }
    void setOnlyFolders(bool only);
    [[nodiscard]] bool isHeld() const
    {
        return m_isHeld;
    }
    void setHeld(bool held);
    [[nodiscard]] bool isLoading() const
    {
        return m_isLoading;
    }

    [[nodiscard]] QList<QUrl> selected() const;
    [[nodiscard]] QList<FileEntry> selectedEntries() const;
    [[nodiscard]] int current() const;
    // How many things there are in this folder, or -1 while it is not known.
    Q_INVOKABLE [[nodiscard]] int itemsIn(int row) const;
    // An empty one for a row that does not exist.
    Q_INVOKABLE [[nodiscard]] Orla::FileEntry entry(int row) const;
    Q_INVOKABLE [[nodiscard]] int rowOf(const QUrl &url) const;
    Q_INVOKABLE [[nodiscard]] bool isSelected(int row) const;
    // The first one after this row whose name begins like this, also from the beginning again.
    Q_INVOKABLE [[nodiscard]] int find(const QString &beginning, int after) const;

    Q_INVOKABLE void select(int row, Orla::FileList::Way way = Only);
    [[nodiscard]] int selectedItems() const;
    // Only the keyboard goes there.
    Q_INVOKABLE void moveTo(int row);
    Q_INVOKABLE void selectAll();
    // These rows, and what was selected before when "with" has it.
    Q_INVOKABLE void selectRows(const QList<int> &rows, const QList<QUrl> &with = {});
    Q_INVOKABLE void clearSelection();
    // How many things there are in each folder, again.
    Q_INVOKABLE void recount();
    // Things that are about to arrive are selected as soon as they are here, and arrived() tells it.
    Q_INVOKABLE void await(const QList<QUrl> &urls);

Q_SIGNALS:
    void countChanged();
    void sortingChanged();
    void showsHiddenChanged();
    void filterChanged();
    void heldChanged();
    void loadingChanged();
    void selectionChanged();
    void itemsChanged();
    void arrived(int row);
    // The same file has another name. The list changes right after it.
    void renamed(const QUrl &from, const QUrl &to);

protected:
    void clearEntries();
    // New ones, and new facts about the ones that are here.
    void put(const QList<FileEntry> &entries);
    void remove(const QList<QUrl> &urls);
    // Only these, and those that are here already stay as they are.
    void replace(const QList<FileEntry> &entries);
    void setLoading(bool loading);

private:
    struct Row {
        FileEntry entry;
        QCollatorSortKey key;
    };

    [[nodiscard]] bool isShown(const FileEntry &entry) const;
    [[nodiscard]] Row rowFor(const FileEntry &entry) const;
    [[nodiscard]] bool isBefore(const Row &one, const Row &other) const;
    void rebuild();
    // The same, after others are shown than before.
    void show();
    void insert(const FileEntry &entry);
    void take(int row);
    void remember(int from); // The rows from this one on.
    void tellSelection();
    void lookForAwaited();
    void countItems(const QUrl &folder) const;
    void countAgain(int row);

    QHash<QUrl, FileEntry> m_all; // Also those that are hidden.
    QList<Row> m_rows;
    QHash<QUrl, int> m_places; // The row of each one.
    QCollator m_collator;
    QString m_sorting;
    bool m_showsHidden = false;
    bool m_onlyFolders = false;
    bool m_foldersAlone = false;
    FileFilter m_filter;
    bool m_isLoading = false;
    struct Change {
        QList<FileEntry> here{};
        QList<QUrl> gone{};
    };
    bool m_isHeld = false;
    QList<Change> m_changes; // In the meantime, in their order.
    QSet<QUrl> m_selected;
    QUrl m_first; // Where the selection began.
    QUrl m_last;  // Where the keyboard is.
    QSet<QUrl> m_awaited;
    QTimer m_patience;
    // How many things there are in each folder. Counted only for those that are shown. The last number stays until the
    // new one.
    struct Count {
        int items = -1;
        int asked = 0; // Which question the answer has to be of.
        bool isOld = true;
    };
    mutable QHash<QUrl, Count> m_items;
    mutable int m_asked = 0;
};
} // namespace Orla
