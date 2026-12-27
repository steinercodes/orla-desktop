#pragma once

#include "app_catalog.h"
#include "choice.h"
#include "item_model.h"
#include "workspace.h"

#include <QAbstractItemModel>

#include <optional>

namespace Orla
{
// Everything of the session that an application can be allowed to see, as it is now, and the names and icons of the
// applications.
class Choices : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("The program has one")
    Q_PROPERTY(QAbstractItemModel *monitors READ monitors CONSTANT)
    Q_PROPERTY(QAbstractItemModel *windows READ windows CONSTANT)

public:
    // Both have to live longer than this object.
    Choices(const Workspace &workspace, const AppCatalog &catalog, QObject *parent = nullptr);

    [[nodiscard]] ItemModel<Choice> *monitors()
    {
        return &m_monitors;
    }
    [[nodiscard]] ItemModel<Choice> *windows()
    {
        return &m_windows;
    }
    void setMonitors(const QList<Choice> &monitors)
    {
        m_monitors.setItems(monitors);
    }

    // Nothing when it is gone, or when it is not of these kinds.
    [[nodiscard]] std::optional<Choice> find(const QString &id, ChoiceKinds kinds) const;

    // By the id that the portal service verified, which has no ".desktop". Nothing when it is not installed.
    [[nodiscard]] std::optional<Choice> application(const QString &id) const;
    [[nodiscard]] bool isInMenu(const QString &id) const;
    // Who asks, for a sentence.
    [[nodiscard]] QString nameOf(const QString &application) const;

    // The monitor where the person works, or empty.
    Q_INVOKABLE [[nodiscard]] QString place() const;

private:
    void readWindows();

    const Workspace &m_workspace;
    const AppCatalog &m_catalog;
    ItemModel<Choice> m_monitors;
    ItemModel<Choice> m_windows;
};
} // namespace Orla
