#include "terminal.h"

#include <QDir>
#include <QProcess>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace Orla
{
Terminal::Terminal(QObject *parent) : QObject(parent)
{
    // The one that Orla proposes first.
    for (const auto &name : {"alacritty"_L1, "foot"_L1, "kitty"_L1, "konsole"_L1, "ptyxis"_L1, "kgx"_L1,
                             "gnome-terminal"_L1, "xfce4-terminal"_L1, "xterm"_L1}) {
        m_program = QStandardPaths::findExecutable(name);
        if (!m_program.isEmpty()) {
            break;
        }
    }
}

void Terminal::open() const
{
    if (isAvailable()) {
        QProcess::startDetached(m_program, QStringList(), QDir::homePath());
    }
}
} // namespace Orla
