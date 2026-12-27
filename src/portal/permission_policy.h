#pragma once

#include <functional>

namespace Orla
{
// The portal service asks once, and then lets every program that it cannot identify take pictures of the screen. This
// makes it ask each time, unless the person has already decided otherwise. "done" comes in any case.
void askUnidentifiedProgramsEveryTime(const std::function<void()> &done);
} // namespace Orla
