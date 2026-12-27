#pragma once

#include "file_list.h"
#include "name_widths.h"

#include <KSharedConfig>

#include <QHash>
#include <QObject>
#include <QPointF>
#include <QPointer>
#include <QRectF>
#include <QSet>
#include <QSize>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>

#include <algorithm>
#include <optional>
#include <utility>

namespace Orla
{
// Where each file of the desktop is: grid(), layout(), place() and arrange() of design/Main.dc.html. A place counts in
// cells, from the first one of the desktop on, so that it is still good with icons or with a screen of another size.
// The files without a place take the first free ones, column by column.
class IconPlaces : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(Orla::FileList *list READ list WRITE setList NOTIFY listChanged)
    Q_PROPERTY(int columns READ columns WRITE setColumns NOTIFY asked)
    Q_PROPERTY(int rows READ rows WRITE setRows NOTIFY asked)
    Q_PROPERTY(QSize cell READ cell WRITE setCell NOTIFY asked)
    // Between two icons, inside of a cell.
    Q_PROPERTY(int gap READ gap WRITE setGap NOTIFY asked)
    // Whether they only stay in whole cells.
    Q_PROPERTY(bool aligned READ isAligned WRITE setAligned NOTIFY asked)
    // How high an icon is: without its name, and each line of that.
    Q_PROPERTY(qreal iconHeight READ iconHeight WRITE setIconHeight NOTIFY asked)
    Q_PROPERTY(qreal nameLine READ nameLine WRITE setNameLine NOTIFY asked)
    Q_PROPERTY(qreal nameWidth READ nameWidth WRITE setNameWidth NOTIFY asked)
    Q_PROPERTY(QFont font READ font WRITE setFont NOTIFY asked)
    Q_PROPERTY(qreal fontSize READ fontSize WRITE setFontSize NOTIFY asked)
    // The rows of the list that have a place, and how many have none because there is no more room.
    Q_PROPERTY(QList<int> shown READ shown NOTIFY laidOut)
    Q_PROPERTY(int left READ left NOTIFY laidOut)
    // Where those are told about: the last cell.
    Q_PROPERTY(QRectF rest READ rest NOTIFY laidOut)
    // Grows with each change, so that bindings on the functions below follow it.
    Q_PROPERTY(int version READ version NOTIFY laidOut)

public:
    explicit IconPlaces(QObject *parent = nullptr);
    // For the tests.
    explicit IconPlaces(const KSharedConfig::Ptr &store, QObject *parent = nullptr);
    ~IconPlaces() override;
    Q_DISABLE_COPY_MOVE(IconPlaces)

    [[nodiscard]] FileList *list() const
    {
        return m_list;
    }
    void setList(FileList *list);
    [[nodiscard]] int columns() const
    {
        return m_columns;
    }
    void setColumns(int columns)
    {
        change(m_columns, std::max(1, columns));
    }
    [[nodiscard]] int rows() const
    {
        return m_rows;
    }
    void setRows(int rows)
    {
        change(m_rows, std::max(1, rows));
    }
    [[nodiscard]] QSize cell() const
    {
        return m_cell;
    }
    void setCell(const QSize &cell)
    {
        change(m_cell, cell);
    }
    [[nodiscard]] int gap() const
    {
        return m_gap;
    }
    void setGap(int gap)
    {
        change(m_gap, gap);
    }
    [[nodiscard]] bool isAligned() const
    {
        return m_isAligned;
    }
    void setAligned(bool aligned)
    {
        change(m_isAligned, aligned);
    }
    [[nodiscard]] qreal iconHeight() const
    {
        return m_iconHeight;
    }
    void setIconHeight(qreal height)
    {
        change(m_iconHeight, height);
    }
    [[nodiscard]] qreal nameLine() const
    {
        return m_nameLine;
    }
    void setNameLine(qreal height)
    {
        change(m_nameLine, height);
    }
    [[nodiscard]] qreal nameWidth() const
    {
        return m_nameWidth;
    }
    void setNameWidth(qreal width)
    {
        change(m_nameWidth, width);
    }
    [[nodiscard]] QFont font() const
    {
        return m_names.font();
    }
    void setFont(const QFont &font);
    [[nodiscard]] qreal fontSize() const
    {
        return m_names.size();
    }
    void setFontSize(qreal size);

    [[nodiscard]] QList<int> shown() const
    {
        return m_shown;
    }
    [[nodiscard]] int left() const;
    [[nodiscard]] QRectF rest() const;
    [[nodiscard]] int version() const
    {
        return m_version;
    }

    // In pixels, from the first cell on. Empty for one without a place.
    Q_INVOKABLE [[nodiscard]] QRectF place(int row) const;
    Q_INVOKABLE [[nodiscard]] QList<int> rowsIn(const QRectF &area) const;
    // Where the arrow keys go to from a row: to the nearest one there. The first and the last ones are by columns.
    Q_INVOKABLE [[nodiscard]] int step(int row, int key, qreal page) const;

    // The person moved these ones by so many pixels.
    Q_INVOKABLE void moveBy(const QList<QUrl> &files, const QPointF &distance);
    // These ones come from another place, to this point. They may not be in the list yet.
    Q_INVOKABLE void putAt(const QList<QUrl> &files, const QPointF &point);
    // Those that arrive with these names go to this point, instead of the first free place. As soon as it is known
    // which ones they are, settle() is for those that have another name.
    Q_INVOKABLE void expect(const QList<QUrl> &files, const QPointF &point);
    Q_INVOKABLE void settle(const QList<QUrl> &files);
    // All of them, column by column: by "name" or by "type".
    Q_INVOKABLE void arrange(const QString &by);

Q_SIGNALS:
    void listChanged();
    void asked();
    void laidOut();

private:
    // Which of the whole cells one of them takes.
    using Cell = std::pair<int, int>;
    static constexpr QPointF nowhere{-1, -1};

    template <typename Value>
    void change(Value &member, const Value &value)
    {
        if (member != value) {
            member = value;
            Q_EMIT asked();
            m_soon.start();
        }
    }
    [[nodiscard]] bool hasPlace(int row) const
    {
        return row >= 0 && row < m_cells.size() && m_cells.at(row) != nowhere;
    }
    void read();
    // This file has this place from now on.
    void own(const QString &name, const QPointF &cell);
    void store();
    void layOut();
    void arrive(int first, int last);
    void rename(const QUrl &from, const QUrl &to);
    // The places that are seen become those that the files have.
    void keepAll();
    void keepSeen();
    void put(const QString &name, QPointF cell, QSet<Cell> &taken);
    [[nodiscard]] Cell cellOf(const QPointF &place) const;
    [[nodiscard]] QSet<Cell> takenBut(const QSet<QString> &names) const;
    [[nodiscard]] QPointF inside(const QPointF &place) const;

    KSharedConfig::Ptr m_store;
    QPointer<FileList> m_list;
    int m_columns = 1;
    int m_rows = 1;
    QSize m_cell{100, 106};
    int m_gap = 4;
    bool m_isAligned = true;
    qreal m_iconHeight = 69;
    qreal m_nameLine = 16;
    qreal m_nameWidth = 76;
    mutable NameWidths m_names;
    int m_version = 0;
    // By the name of the file, in cells: what the person or Orla chose.
    QHash<QString, QPointF> m_own;
    // Of each row, in cells, or "nowhere".
    QList<QPointF> m_cells;
    QList<int> m_shown;
    // What is about to arrive: the names, where to, and those that are already there.
    QSet<QString> m_awaited;
    std::optional<QPointF> m_awaitedPlace;
    QSet<QString> m_arrived;
    QTimer m_soon;
    QTimer m_storing;
};
} // namespace Orla
