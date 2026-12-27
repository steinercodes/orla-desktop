#pragma once

#include "launch_command.h"

#include <QList>
#include <QString>
#include <QUrl>

#include <optional>

namespace Orla
{
struct OpenRequest {
    QString application;       // The id of its desktop entry.
    QString activationToken{}; // Lets its window take the focus.
    QStringList arguments{};   // After its own, only for the applications of Orla.
    QList<QUrl> files{};       // Where its desktop entry wants them. One that takes a single one is opened for each.
    QString terminal{};        // The one that the person chose, or empty for the proposed one.
};

// Starts the application on its own: it goes on when the program that opened it ends.
[[nodiscard]] std::optional<LaunchProblem> openApplication(const OpenRequest &request);
} // namespace Orla
