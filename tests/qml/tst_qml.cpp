#ifdef ORLA_CALENDAR_SAMPLES
#include "calendar_samples.h"
#endif
#ifdef ORLA_FILES_SAMPLES
#ifndef ORLA_FILES_MEASURES
#define ORLA_FILES_MEASURES "reference/files.json"
#endif
#include "files_samples.h"
#include "icon_provider.h"
#include "thumbnails.h"
#endif
#ifdef ORLA_NOTICES_SAMPLES
#include "icon_provider.h"
#include "notice_pictures.h"
#include "notice_shell.h"
#endif
#ifdef ORLA_PORTAL_SAMPLES
#include "portal_samples.h"
#endif
#ifdef ORLA_PROGRAM_PICTURES
#include "background_programs.h"
#include "sent_pictures.h"
#endif
#ifdef ORLA_SERVICE_SAMPLES
#include "service_samples.h"
#endif
#ifdef ORLA_SETTINGS_SAMPLES
#include "icon_provider.h"
#include "settings_samples.h"
#endif
#ifdef ORLA_SHELL_SAMPLES
#include "notice_samples.h"
#include "shell_samples.h"
#endif

#ifdef ORLA_APP_MEASURES
#include <KConfigGroup>
#include <KSharedConfig>
#endif

#include <QAccessible>
#include <QAccessibleActionInterface>
#include <QAccessibleInterface>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMetaEnum>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QTest>
#include <QtQuickTest>

using namespace Qt::StringLiterals;

// What an assistive program reads from an item and can do with it.
class Reader : public QObject
{
    Q_OBJECT

public:
    explicit Reader(QObject *parent) : QObject(parent)
    {
        QAccessible::setActive(true);
    }

    Q_INVOKABLE QVariantMap read(QQuickItem *item) const
    {
        QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(item);
        if (!interface) {
            return {};
        }
        const QAccessible::State state = interface->state();
        QVariantMap result{
            {u"role"_s, QString::fromLatin1(QMetaEnum::fromType<QAccessible::Role>().valueToKey(interface->role()))},
            {u"name"_s, interface->text(QAccessible::Name)},
            {u"description"_s, interface->text(QAccessible::Description)},
            {u"checkable"_s, bool(state.checkable)},
            {u"checked"_s, bool(state.checked)},
            {u"selected"_s, bool(state.selected)},
            {u"disabled"_s, bool(state.disabled)},
            {u"focused"_s, bool(state.focused)},
            {u"invisible"_s, bool(state.invisible)},
            {u"readOnly"_s, bool(state.readOnly)},
        };
        if (QAccessibleValueInterface *value = interface->valueInterface()) {
            result.insert(u"value"_s, value->currentValue());
        }
        if (QAccessibleTextInterface *text = interface->textInterface()) {
            result.insert(u"content"_s, text->text(0, text->characterCount()));
        }
        return result;
    }

    // Asks for the main action, as a screen reader does.
    Q_INVOKABLE bool activate(QQuickItem *item) const
    {
        QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(item);
        QAccessibleActionInterface *action = interface ? interface->actionInterface() : nullptr;
        if (!action) {
            return false;
        }
        for (const QString &name :
             {QAccessibleActionInterface::pressAction(), QAccessibleActionInterface::toggleAction()}) {
            if (action->actionNames().contains(name)) {
                action->doAction(name);
                return true;
            }
        }
        return false;
    }
};

#ifdef ORLA_APP_MEASURES
// Changes a group of the preferences of the test as another program of Orla does.
class OtherProgram : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    Q_INVOKABLE static void store(const QString &group, const QVariantMap &values)
    {
        // Other flags give another object for the same file.
        const auto config = KSharedConfig::openConfig(u"orlarc"_s, KConfig::FullConfig);
        config->reparseConfiguration();
        KConfigGroup entries = config->group(group);
        for (const auto &[name, value] : values.asKeyValueRange()) {
            entries.writeEntry(name, value.toString(), KConfigBase::Notify);
        }
        config->syncNow();
    }
};
#endif

class Setup : public QObject
{
    Q_OBJECT

public slots:
#ifdef ORLA_SERVICE_SAMPLES
    static void applicationAvailable()
    {
        ServiceSamples::services();
    }
#endif
#ifdef ORLA_FILES_SAMPLES
    // KIO lists a folder again up to half a second after a change. Ending in the middle of it would leave the job
    // behind.
    static void cleanupTestCase()
    {
        QTest::qWait(1000);
    }
#endif
    void qmlEngineAvailable(QQmlEngine *engine)
    {
        engine->rootContext()->setContextProperty(u"reader"_s, new Reader(engine));
#ifdef ORLA_SERVICE_SAMPLES
        engine->rootContext()->setContextProperty(u"services"_s, new ServiceSamples(engine));
#endif
#ifdef ORLA_PROGRAM_PICTURES
        engine->addImageProvider(
            u"program"_s, new Orla::SentPictures(Orla::SentPicture::Icon, [engine](const QString &id) {
                return engine->singletonInstance<Orla::BackgroundPrograms *>("Orla.Services", "BackgroundPrograms")
                    ->picture(id);
            }));
#endif
#ifdef ORLA_FILES_SAMPLES
        engine->addImageProvider(u"application"_s, new Orla::IconProvider);
        engine->addImageProvider(u"picture"_s, new Orla::PictureProvider);
        engine->addImageProvider(u"thumbnail"_s, new Orla::ThumbnailProvider);
        engine->rootContext()->setContextProperty(u"disk"_s, new FilesSamples(engine));
        engine->rootContext()->setContextProperty(u"prototype"_s,
                                                  read(QStringLiteral(ORLA_FILES_MEASURES)).toVariant());
#endif
#ifdef ORLA_APP_MEASURES
        engine->rootContext()->setContextProperty(u"otherProgram"_s, new OtherProgram(engine));
        engine->rootContext()->setContextProperty(u"prototype"_s, read(QStringLiteral(ORLA_APP_MEASURES)).toVariant());
#endif
#ifdef ORLA_CALENDAR_SAMPLES
        engine->rootContext()->setContextProperty(u"calendar"_s, new CalendarSamples(engine));
#endif
#ifdef ORLA_NOTICES_SAMPLES
        engine->addImageProvider(u"application"_s, new Orla::IconProvider);
        engine->addImageProvider(u"notice"_s, new Orla::NoticePictures);
        engine->rootContext()->setContextProperty(u"shell"_s, new NoticeShell(engine));
        engine->rootContext()->setContextProperty(u"prototype"_s, read(u"reference/notices.json"_s).toVariant());
#endif
#ifdef ORLA_PORTAL_SAMPLES
        engine->rootContext()->setContextProperty(u"samples"_s, new PortalSamples(engine));
#endif
#ifdef ORLA_SETTINGS_SAMPLES
        engine->addImageProvider(u"application"_s, new Orla::IconProvider);
        engine->rootContext()->setContextProperty(u"samples"_s, new SettingsSamples(engine));
        engine->rootContext()->setContextProperty(u"prototype"_s, read(u"reference/settings.json"_s).toVariant());
#endif
#ifdef ORLA_SHELL_SAMPLES
        engine->rootContext()->setContextProperty(u"samples"_s, new ShellSamples(engine));
        engine->rootContext()->setContextProperty(u"program"_s, new NoticeSamples(engine));
        engine->rootContext()->setContextProperty(u"prototypeShell"_s, read(u"reference/shell.json"_s).toVariant());
#endif
        engine->rootContext()->setContextProperty(u"textSamples"_s, readList(u"text.json"_s));
        engine->rootContext()->setContextProperty(u"textMeasures"_s, readList(u"reference/text.json"_s));
        engine->rootContext()->setContextProperty(u"lockMeasures"_s, read(u"reference/lock.json"_s).toVariant());
        engine->rootContext()->setContextProperty(u"lockPeople"_s, read(u"people.json"_s).toVariant());
    }

private:
    static QJsonDocument read(const QString &name)
    {
        QFile file(QStringLiteral(ORLA_VISUAL_DIR "/") + name);
        return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()) : QJsonDocument();
    }
    static QVariantList readList(const QString &name)
    {
        return read(name).array().toVariantList();
    }
};

QUICK_TEST_MAIN_WITH_SETUP(orla, Setup)

#include "tst_qml.moc"
