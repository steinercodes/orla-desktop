#include "app_host.h"

// The calculator of Orla.
int main(int argc, char **argv)
{
    return Orla::runApplication(argc, argv,
                                {.name = "Calculator", .module = "Orla.CalculatorApp", .usage = {}, .prepare = {}});
}
