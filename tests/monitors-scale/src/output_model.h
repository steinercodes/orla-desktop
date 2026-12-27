#pragma once

#include <QAbstractListModel>
#include <QStringList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace orla::proof {

// Outputs that need a set of shell surfaces. Rows of outputs that stay are never rebuilt.
class OutputModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created by the program")

public:
    enum Role { NameRole = Qt::UserRole, PrimaryRole };

    using QAbstractListModel::QAbstractListModel;

    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    void setOutputs(const QStringList &names);
    void setPrimary(const QString &name);

private:
    QStringList m_names;
    QString m_primary;
};

} // namespace orla::proof
