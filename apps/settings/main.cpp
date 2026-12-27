#include "app_host.h"
#include "program_list.h"
#include "sound.h"

#include <QQmlEngine>

// The settings of Orla. The argument is the name of a section, such as "look" (apps/settings/qml/Sections.qml).
int main(int argc, char **argv)
{
    const auto prepare = [](QQmlEngine &engine) {
        const auto *programs = engine.singletonInstance<Orla::ProgramList *>("Orla.SettingsApp", "Programs");
        engine.singletonInstance<Orla::Sound *>("Orla.Services", "Sound")
            ->setRecognize([programs](const Orla::Process &process) {
                const Orla::Program known = programs->find(process.entry, process.program);
                return Orla::KnownProgram{
                    .application = known.application, .name = known.name, .icon = known.icon, .ownIcon = known.ownIcon};
            });
    };
    return Orla::runApplication(
        argc, argv, {.name = "Settings", .module = "Orla.SettingsApp", .usage = "section", .prepare = prepare});
}
