#include "restart_policy.h"

namespace Orla
{
RestartPolicy::Step RestartPolicy::failed(std::chrono::milliseconds open)
{
    m_failures = open >= healthy ? 1 : m_failures + 1;
    return m_failures >= failuresToAsk ? Step::Ask : m_failures >= failuresToSafe ? Step::OpenSafe : Step::Open;
}
} // namespace Orla
