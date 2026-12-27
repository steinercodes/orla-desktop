#include "icon_provider.h"

#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using Orla::IconProvider;

// The icons of applications that are installed while the session is open (found in the virtual machine, spec 0037).
class ApplicationIconsTest : public QObject
{
    Q_OBJECT

private slots:
    void newOnesAreFound()
    {
        const QString data = qEnvironmentVariable("XDG_DATA_DIRS");
        QVERIFY(data.startsWith(QDir::tempPath()));
        IconProvider icons;
        QVERIFY(!isThere(icons, u"first"_s));

        // The folder itself is new.
        install(data, u"first"_s);
        IconProvider::lookAgain();
        QVERIFY(isThere(icons, u"first"_s));
        QVERIFY(!isThere(icons, u"second"_s));

        // And now only the icon.
        install(data, u"second"_s);
        IconProvider::lookAgain();
        QVERIFY(isThere(icons, u"first"_s));
        QVERIFY(isThere(icons, u"second"_s));

        QVERIFY(QFile::remove(data + u"/icons/hicolor/48x48/apps/first.png"_s));
        IconProvider::lookAgain();
        QVERIFY(!isThere(icons, u"first"_s));
    }

private:
    static bool isThere(IconProvider &icons, const QString &name)
    {
        QSize size;
        const QPixmap picture = icons.requestPixmap(name, &size, QSize(48, 48));
        return picture.size() == QSize(48, 48) && picture.toImage().pixelColor(24, 24) == QColor(Qt::red);
    }
    static void install(const QString &data, const QString &name)
    {
        const QString theme = data + "/icons/hicolor"_L1;
        QVERIFY(QDir().mkpath(theme + "/48x48/apps"_L1));
        QFile index(theme + "/index.theme"_L1);
        QVERIFY(index.open(QIODevice::WriteOnly));
        index.write("[Icon Theme]\nName=Hicolor\nDirectories=48x48/apps\n\n[48x48/apps]\nSize=48\nType=Threshold\n");
        QPixmap picture(48, 48);
        picture.fill(Qt::red);
        QVERIFY(picture.save(theme + "/48x48/apps/"_L1 + name + ".png"_L1));
    }
};

int main(int argc, char **argv)
{
    const QTemporaryDir directory;
    for (const char *name : {"DATA_HOME", "DATA_DIRS"}) {
        qputenv(QByteArray("XDG_").append(name).constData(),
                QFile::encodeName(directory.filePath(QString::fromLatin1(name))));
    }
    const QGuiApplication application(argc, argv);
    ApplicationIconsTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_application_icons.moc"
