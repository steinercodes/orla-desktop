#include "app_host.h"

// The calendar of Orla. It opens at today, or at the day of its argument: "2026-12-24".
int main(int argc, char **argv)
{
    return Orla::runApplication(argc, argv,
                                {.name = "Calendar", .module = "Orla.CalendarApp", .usage = "[DAY]", .prepare = {}});
}
