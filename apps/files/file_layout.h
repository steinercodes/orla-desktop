#pragma once

#include "file_list.h"
#include "name_widths.h"

#include <QObject>
#include <QPointer>
#include <QRectF>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Where each file of a list goes, in a grid (.fg of design/orla-kit.css) or in lines (.fr). It knows the place of all
// of them, also of the ones that nobody drew: only those that are seen have an item. A line of the grid is as high as
// the longest name that it has, up to two lines of text.
class FileLayout : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(Orla::FileList *list READ list WRITE setList NOTIFY listChanged)
    Q_PROPERTY(qreal width MEMBER m_width WRITE setWidth NOTIFY asked)
    Q_PROPERTY(bool grid MEMBER m_isGrid WRITE setGrid NOTIFY asked)
    // Of a name in the grid, where the text wraps.
    Q_PROPERTY(QFont font READ font WRITE setFont NOTIFY asked)
    Q_PROPERTY(qreal fontSize READ fontSize WRITE setFontSize NOTIFY asked)
    Q_PROPERTY(qreal nameLine MEMBER m_nameLine WRITE setNameLine NOTIFY asked)
    Q_PROPERTY(qreal namePadding MEMBER m_namePadding WRITE setNamePadding NOTIFY asked)
    Q_PROPERTY(int minimumTile MEMBER m_minimumTile WRITE setMinimumTile NOTIFY asked)
    Q_PROPERTY(int gap MEMBER m_gap WRITE setGap NOTIFY asked)
    // Of a tile, without its name.
    Q_PROPERTY(int tileHeight MEMBER m_tileHeight WRITE setTileHeight NOTIFY asked)
    Q_PROPERTY(int rowHeight MEMBER m_rowHeight WRITE setRowHeight NOTIFY asked)
    Q_PROPERTY(int columns READ columns NOTIFY laidOut)
    Q_PROPERTY(qreal height READ height NOTIFY laidOut)
    // Grows with each change, so that bindings on the functions below follow it.
    Q_PROPERTY(int version READ version NOTIFY laidOut)

public:
    explicit FileLayout(QObject *parent = nullptr);

    [[nodiscard]] FileList *list() const
    {
        return m_list;
    }
    void setList(FileList *list);
    void setWidth(qreal width);
    void setGrid(bool grid);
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
    void setNameLine(qreal height);
    void setNamePadding(qreal padding);
    void setMinimumTile(int width);
    void setGap(int gap);
    void setTileHeight(int height);
    void setRowHeight(int height);

    [[nodiscard]] int columns() const
    {
        return m_columns;
    }
    [[nodiscard]] qreal height() const
    {
        return m_tops.isEmpty() ? 0 : m_tops.constLast() - (m_isGrid ? m_gap : 0);
    }
    [[nodiscard]] int version() const
    {
        return m_version;
    }
    Q_INVOKABLE [[nodiscard]] QRectF place(int row) const;
    // The first row of the first line that is seen from here on, and the first one after what is seen until there.
    Q_INVOKABLE [[nodiscard]] int firstAt(qreal top) const;
    Q_INVOKABLE [[nodiscard]] int endAt(qreal bottom) const;
    Q_INVOKABLE [[nodiscard]] QList<int> rowsIn(const QRectF &area) const;
    // Where the arrow keys go to from a row. "page" is how much is seen, for PageUp and PageDown.
    Q_INVOKABLE [[nodiscard]] int step(int row, int key, qreal page) const;

Q_SIGNALS:
    void listChanged();
    void asked();
    void laidOut();

private:
    template <typename Value>
    void change(Value FileLayout::*member, const Value &value);
    void layOut();
    [[nodiscard]] int lines() const;
    [[nodiscard]] int lineAt(qreal y) const;

    QPointer<FileList> m_list;
    qreal m_width = 0;
    bool m_isGrid = true;
    NameWidths m_names;
    qreal m_nameLine = 16;
    qreal m_namePadding = 6;
    int m_minimumTile = 108;
    int m_gap = 4;
    int m_tileHeight = 83;
    int m_rowHeight = 38;
    int m_columns = 1;
    int m_version = 0;
    QList<qreal> m_tops{0}; // Where each line begins, and where the last one ends.
    QTimer m_soon;
};
} // namespace Orla
