#include "shortcut_claim.h"

namespace orla::proof {

bool isUsable(const QKeySequence &sequence)
{
    return !sequence.isEmpty() && sequence[0].key() != Qt::Key_unknown;
}

Claim claimShortcut(ShortcutRegistry &registry, QAction &action, const QKeySequence &sequence)
{
    if (!isUsable(sequence)) {
        return {.status = ClaimStatus::Invalid, .owners = {}};
    }
    if (!registry.isAvailable()) {
        return {.status = ClaimStatus::Unavailable, .owners = {}};
    }
    if (const QStringList owners = registry.owners(sequence); !owners.isEmpty()) {
        return {.status = ClaimStatus::Taken, .owners = owners};
    }
    if (!registry.bind(action, sequence)) {
        return {.status = ClaimStatus::Taken, .owners = registry.owners(sequence)};
    }
    return {.status = ClaimStatus::Registered, .owners = {}};
}

} // namespace orla::proof
