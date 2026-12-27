#pragma once

#include <QAbstractListModel>
#include <QRect>

#include <cstdint>

namespace Orla
{
struct Output {
    QString name{};
    QRect geometry{}; // In the coordinates of all monitors together.

    bool operator==(const Output &) const = default;
};

// The monitors that have a bar and a wallpaper. The rows of a monitor that stays are never built again.
class OutputModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role : std::uint16_t { Name = Qt::UserRole, Geometry, Primary };

    using QAbstractListModel::QAbstractListModel;

    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    void setOutputs(const QList<Output> &outputs);
    // The one with this point, or without a name when there is none.
    [[nodiscard]] Output at(const QPoint &point) const;
    // The one that shows most of this area, or the nearest one when it is outside of all of them.
    [[nodiscard]] Output of(const QRect &area) const;
    // The one with the dock. Another one takes its place while it does not exist.
    void setPrimary(const QString &name);

private:
    [[nodiscard]] QString primary() const;

    QList<Output> m_outputs;
    QString m_primary;
};
} // namespace Orla
