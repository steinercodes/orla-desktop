// A surface of the desktop that goes to one edge and at once to another one, on a slow graphics card. The first change
// goes out with a frame of before, so KWin answers with a size. The answer comes while the frame of the second change
// is drawn. Prints its size in the end of each round, for tests/shell/test_layout.py.
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickWindow>
#include <QScreen>
#include <QSemaphore>
#include <QTextStream>
#include <QThread>
#include <QTimer>

#include <chrono>
#include <memory>
#include <utility>

using namespace std::chrono_literals;
using namespace Qt::StringLiterals;

namespace
{
constexpr int allRounds = 10;
constexpr auto scene = R"(
import QtQuick
import Orla.Surfaces

Window {
    id: root

    // As the dock: as long as the edge, and thicker on a side of the screen.
    property string side: "top"
    readonly property bool upright: side === "left" || side === "right"

    flags: Qt.FramelessWindowHint
    visible: surface.ready

    LayerSurface {
        id: surface

        window: root
        output: Qt.application.screens[0].name
        role: "dock"
        layer: LayerSurface.Above
        edges: (root.upright ? Qt.TopEdge | Qt.BottomEdge : Qt.LeftEdge | Qt.RightEdge)
            | ({ top: Qt.TopEdge, bottom: Qt.BottomEdge, left: Qt.LeftEdge, right: Qt.RightEdge })[root.side]
        thickness: root.upright ? 180 : 120
    }
    Rectangle {
        anchors.fill: parent
        color: "teal"
    }
}
)";
} // namespace

int main(int argc, char *argv[])
{
    const QGuiApplication application(argc, argv);
    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData(scene, QUrl(u"qrc:/edge_program.qml"_s));
    const std::unique_ptr<QObject> object(component.create());
    auto *window = qobject_cast<QQuickWindow *>(object.get());
    if (!window) {
        QTextStream(stderr) << component.errorString();
        return 1;
    }

    int rounds = 0;
    bool changesAgain = false;
    QSemaphore swapped;
    const auto last = [&rounds] { return rounds % 2 ? u"bottom"_s : u"top"_s; };
    // The thread that draws tells it, and stays a while with that frame.
    QObject::connect(window, &QQuickWindow::afterRendering, window, [&] {
        if (std::exchange(changesAgain, false)) {
            swapped.tryAcquire(swapped.available());
            // LayerSurface begins with this one. The frame goes out before it tells the edge.
            window->resize(window->screen()->size().width(), 120);
            swapped.tryAcquire(1, 1s);
            window->setProperty("side", last());
        }
    });
    QObject::connect(window, &QQuickWindow::afterRendering, window, [] { QThread::sleep(20ms); }, Qt::DirectConnection);
    QObject::connect(
        window, &QQuickWindow::frameSwapped, window, [&swapped] { swapped.release(); }, Qt::DirectConnection);

    QTimer turn;
    QObject::connect(&turn, &QTimer::timeout, window, [&] {
        if (rounds > 0) {
            QTextStream(stdout) << last() << ' ' << window->width() << ' ' << window->height() << Qt::endl;
        }
        if (rounds == allRounds) {
            QCoreApplication::quit();
            return;
        }
        ++rounds;
        changesAgain = true;
        window->setProperty("side", rounds % 2 ? u"right"_s : u"left"_s);
    });
    turn.start(400ms);
    return QGuiApplication::exec();
}
