#pragma once

#include <QKeySequence>
#include <QStringList>

class QAction;

namespace orla::proof {

// What the claim needs from the service that owns the global shortcuts of the session.
class ShortcutRegistry
{
public:
    ShortcutRegistry() = default;
    virtual ~ShortcutRegistry() = default;

    [[nodiscard]] virtual bool isAvailable() const = 0;
    // Other programs that already answer to the sequence.
    [[nodiscard]] virtual QStringList owners(const QKeySequence &sequence) const = 0;
    // Returns whether the sequence now triggers the action.
    [[nodiscard]] virtual bool bind(QAction &action, const QKeySequence &sequence) = 0;

protected:
    ShortcutRegistry(const ShortcutRegistry &) = default;
    ShortcutRegistry &operator=(const ShortcutRegistry &) = default;
};

enum class ClaimStatus { Registered, Taken, Unavailable, Invalid };

struct Claim {
    ClaimStatus status = ClaimStatus::Invalid;
    QStringList owners;
};

[[nodiscard]] bool isUsable(const QKeySequence &sequence);
// Registers a shortcut only when it is free. It never takes one from another program.
[[nodiscard]] Claim claimShortcut(ShortcutRegistry &registry, QAction &action, const QKeySequence &sequence);

} // namespace orla::proof
