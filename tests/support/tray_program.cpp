// A program without a window, as those of Qt are: only its icon, with a menu. It writes what is chosen.
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QMenu>
#include <QPixmap>
#include <QSystemTrayIcon>
#include <QTextStream>

int main(int argc, char **argv)
{
    const QApplication application(argc, argv);
    QApplication::setQuitOnLastWindowClosed(false);
    QApplication::setApplicationDisplayName(QStringLiteral("Barco de Qt"));
    const auto write = [](const QString &what) { QTextStream(stdout) << what << Qt::endl; };

    QMenu menu;
    menu.addAction(QStringLiteral("&Içar as velas"), &menu, [&write] { write(QStringLiteral("chosen sails")); });
    menu.addSeparator();
    QMenu *course = menu.addMenu(QStringLiteral("Rumo"));
    auto *one = new QActionGroup(course);
    for (const QString &name : {QStringLiteral("Norte"), QStringLiteral("Sul")}) {
        QAction *line = course->addAction(name, course, [&write, name] { write(QStringLiteral("chosen ") + name); });
        line->setCheckable(true);
        one->addAction(line);
    }
    one->actions().constFirst()->setChecked(true);

    QPixmap picture(32, 32);
    picture.fill(QColor(20, 120, 200));
    QSystemTrayIcon icon{QIcon(picture)};
    icon.setToolTip(QStringLiteral("No porto"));
    icon.setContextMenu(&menu);
    QObject::connect(&icon, &QSystemTrayIcon::activated, &icon, [&write](QSystemTrayIcon::ActivationReason reason) {
        write(QStringLiteral("activated %1").arg(reason));
    });
    icon.show();
    return QApplication::exec();
}
