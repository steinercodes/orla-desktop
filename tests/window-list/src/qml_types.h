#pragma once

#include "window_list_model.h"

#include <QtQmlIntegration/qqmlintegration.h>

// Exposes the core model to QML tooling without making the core library depend on QML.
struct WindowListModelForeign {
    Q_GADGET
    QML_FOREIGN(orla::proof::WindowListModel)
    QML_NAMED_ELEMENT(WindowListModel)
    QML_UNCREATABLE("Provided by the application")
};
