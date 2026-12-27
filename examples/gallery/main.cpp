#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>

using namespace Qt::StringLiterals;

int main(int argc, char **argv)
{
    QGuiApplication application(argc, argv);
    QGuiApplication::setApplicationName(u"orla-gallery"_s);
    QGuiApplication::setDesktopFileName(u"orla-gallery"_s);

    QCommandLineParser parser;
    parser.addHelpOption();
    const QCommandLineOption page(u"page"_s, u"Open on the page with this number, from 0."_s, u"number"_s, u"0"_s);
    parser.addOption(page);
    parser.process(application);

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral(ORLA_QML_DIR)); // Not installed: it runs from the build directory.
    engine.setInitialProperties({{u"page"_s, parser.value(page).toInt()}});
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &application, [] { QCoreApplication::exit(1); },
        Qt::QueuedConnection);
    engine.loadFromModule("Orla.Gallery", "Main");
    return QGuiApplication::exec();
}
