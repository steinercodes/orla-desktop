#include "app_host.h"

// The notes of Orla. The arguments are texts to write in.
int main(int argc, char **argv)
{
    return Orla::runApplication(
        argc, argv,
        {.name = "Notes", .module = "Orla.NotesApp", .usage = "file", .opensFiles = true, .hasManyWindows = true});
}
