#include <QCoreApplication>
#include <QLoggingCategory>
#include <QQmlEngineExtensionPlugin>
#include <QTranslator>

#include <QtCore/qtsymbolmacros.h>

using namespace Qt::StringLiterals;

QT_DECLARE_EXTERN_SYMBOL_VOID(qml_register_types_Orla)

// Besides the types, gives Orla its language. Every program imports this module, so none can forget it.
class OrlaPlugin : public QQmlEngineExtensionPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QQmlEngineExtensionInterface_iid)

public:
    explicit OrlaPlugin(QObject *parent = nullptr) : QQmlEngineExtensionPlugin(parent)
    {
        QT_KEEP_SYMBOL(qml_register_types_Orla)
    }

    // In the thread of the engine, and before the first text is asked for.
    void initializeEngine(QQmlEngine *, const char *) override
    {
        static bool installed = false;
        if (installed) {
            return;
        }
        installed = true;
        // Portuguese whatever the language of the system is, because it is the only translation.
        auto *translator = new QTranslator(QCoreApplication::instance());
        if (!translator->load(u":/i18n/orla_pt_BR.qm"_s) || !QCoreApplication::installTranslator(translator)) {
            qWarning("Orla: the Portuguese texts did not load");
        }
    }
};

#include "plugin.moc"
