#include "app_host.h"

// The clock of Orla. The purposes are its other two pages.
int main(int argc, char **argv)
{
    return Orla::runApplication(argc, argv,
                                {.name = "Clock",
                                 .module = "Orla.ClockApp",
                                 .usage = {},
                                 .purposes = {QStringLiteral("stopwatch"), QStringLiteral("timer")},
                                 .prepare = {}});
}
