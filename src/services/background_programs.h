#pragma once

#include "background_program.h"
#include "process.h"
#include "program_menu.h"

#include <QDBusConnection>
#include <QDBusContext>
#include <QHash>
#include <QImage>
#include <QPoint>
#include <QTimer>

class QDBusServiceWatcher;
class QJSEngine;
class QQmlEngine;

namespace Orla
{
// The programs of the session that go on without a window, as they announce themselves with StatusNotifierItem. This is
// both parts of that standard: who keeps the list and who shows it.
class BackgroundPrograms : public QObject, protected QDBusContext
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // In the order in which they came.
    Q_PROPERTY(QList<Orla::BackgroundProgram> all READ all NOTIFY changed)
    // False while another program keeps the list of the session.
    Q_PROPERTY(bool serving READ isServing NOTIFY changed)
    Q_PROPERTY(Orla::ProgramMenu *menu READ menu CONSTANT)

public:
    static constexpr qsizetype most = 40;

    explicit BackgroundPrograms(const QDBusConnection &bus = QDBusConnection::sessionBus(), QObject *parent = nullptr);
    ~BackgroundPrograms() override;
    static BackgroundPrograms *create(QQmlEngine *engine, QJSEngine *);

    // How to know the application of a program. Without it, the program is believed.
    void setRecognize(Recognize recognize);

    [[nodiscard]] QList<BackgroundProgram> all() const;
    [[nodiscard]] bool isServing() const
    {
        return m_serving;
    }
    [[nodiscard]] ProgramMenu *menu()
    {
        return &m_menu;
    }
    [[nodiscard]] QImage picture(const QString &id) const;

    // What a click on it does. The token lets a window of it take the focus. One that only has a menu shows that.
    Q_INVOKABLE void use(const QString &id, const QString &activationToken, const QPoint &place);
    // Only the token, before a line of its menu does something.
    Q_INVOKABLE void prepare(const QString &id, const QString &activationToken);
    Q_INVOKABLE void openMenu(const QString &id, const QPoint &place);

    // The standard.
    void add(const QString &name, const QString &sender);
    [[nodiscard]] QStringList names() const;

Q_SIGNALS:
    void changed();
    // It did what a click on it does.
    void used(const QString &id);
    // It does nothing with a click, or not any more.
    void failed(const QString &name);
    // For the programs of the session.
    void added(const QString &name);
    void removed(const QString &name);

private Q_SLOTS:
    void itemChanged();

private:
    struct Item {
        QString program{}; // Its connection.
        QString name{};    // The other one that it has only for this, or nothing.
        QString path{};
        Process process{};
        QVariantMap known{};
        QString menu{};
        QImage image{};
        BackgroundProgram shown{};
        bool answered = false;
        int silences = 0; // How often it had no time to answer, one after the other.
        int question = 0;
        qint64 asked = 0;
        bool waits = false;
    };

    void serve();
    void meet(const QString &program, const QString &path, const QString &name);
    void ask(const QString &id);
    void askSoon(const QString &id);
    void describe(Item &item);
    // Everything of this connection or name.
    void forget(const QString &program);
    // Only this one.
    void remove(const QString &id);
    [[nodiscard]] QDBusPendingCall call(const Item &item, const QString &method, const QVariantList &arguments) const;

    QDBusConnection m_bus;
    QDBusServiceWatcher *m_programs;
    ProgramMenu m_menu;
    Recognize m_recognize;
    QStringList m_order;
    QHash<QString, Item> m_items;
    int m_count = 0;
    QString m_asked; // The one whose menu is open.
    bool m_serving = false;
};
} // namespace Orla
