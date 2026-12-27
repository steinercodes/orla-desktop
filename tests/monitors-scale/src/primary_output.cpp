#include "primary_output.h"

namespace orla::proof {

QString primaryOutput(const QList<OutputState> &outputs)
{
    const OutputState *primary = nullptr;
    for (const OutputState &output : outputs) {
        if (output.enabled && (!primary || output.priority < primary->priority)) {
            primary = &output;
        }
    }
    return primary ? primary->name : QString();
}

} // namespace orla::proof
