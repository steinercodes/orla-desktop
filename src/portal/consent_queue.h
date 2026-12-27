#pragma once

#include "choice.h"
#include "item_model.h"

#include <QList>
#include <QQuickWindow>
#include <QTimer>

#include <chrono>
#include <functional>

namespace Orla
{
enum class ConsentAnswer : quint8 {
    Accepted,
    Rejected,  // With the button that refuses.
    Dismissed, // Closed without an answer, for example with Escape.
    Withdrawn, // The application no longer needs it.
};

struct ConsentQuestion {
    QString asker{}; // The id of the application. All those that nobody can identify share an empty one.
    QString title{};
    QString body{};
    QString acceptText{};
    QString rejectText{};
    ChoiceKinds kinds{};          // Without any it is a plain question.
    QList<Choice> applications{}; // For the kind of that name.
};

// The questions of all applications, shown one at a time. Nothing is ever accepted by default.
class ConsentQueue : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("The program has one")
    Q_PROPERTY(bool active READ isActive NOTIFY currentChanged)
    Q_PROPERTY(QString title READ title NOTIFY currentChanged)
    Q_PROPERTY(QString body READ body NOTIFY currentChanged)
    Q_PROPERTY(QString acceptText READ acceptText NOTIFY currentChanged)
    Q_PROPERTY(QString rejectText READ rejectText NOTIFY currentChanged)
    Q_PROPERTY(bool offersMonitors READ offersMonitors NOTIFY currentChanged)
    Q_PROPERTY(bool offersWindows READ offersWindows NOTIFY currentChanged)
    Q_PROPERTY(bool offersApplications READ offersApplications NOTIFY currentChanged)
    // Of the question on the screen. They may change while it is there.
    Q_PROPERTY(QAbstractItemModel *applications READ applications CONSTANT)
    Q_PROPERTY(int applicationCount READ applicationCount NOTIFY applicationsChanged)
    Q_PROPERTY(bool acceptReady READ isAcceptReady NOTIFY acceptReadyChanged)

public:
    struct Reply {
        ConsentAnswer answer = ConsentAnswer::Withdrawn;
        QString choice{};          // Empty unless something was chosen.
        QString activationToken{}; // Lets the chosen application take the focus.
    };
    using Callback = std::function<void(const Reply &reply)>;
    // Asks the compositor for a token of that window, for an application.
    using TokenMaker =
        std::function<void(QQuickWindow *window, const QString &application, std::function<void(const QString &)>)>;
    using Id = quint64;

    // An application that asks again and again could otherwise keep the person busy forever.
    static constexpr qsizetype mostOfOne = 3;
    static constexpr qsizetype most = 20;

    // Who opened a question did not read it yet, so accepting it does nothing for this long.
    explicit ConsentQueue(std::chrono::milliseconds readingTime, QObject *parent = nullptr);

    void setTokenMaker(TokenMaker maker)
    {
        m_makeToken = std::move(maker);
    }

    // One too many is withdrawn right after this.
    Id ask(ConsentQuestion question, Callback callback);
    void withdraw(Id id);
    // While it waits for the answer.
    void setApplications(Id id, const QList<Choice> &applications);

    // No question appears until every pause is over.
    void pause();
    void resume();

    [[nodiscard]] bool isActive() const
    {
        return m_isShown;
    }
    [[nodiscard]] QString title() const
    {
        return current().title;
    }
    [[nodiscard]] QString body() const
    {
        return current().body;
    }
    [[nodiscard]] QString acceptText() const
    {
        return current().acceptText;
    }
    [[nodiscard]] QString rejectText() const
    {
        return current().rejectText;
    }
    [[nodiscard]] bool offersMonitors() const
    {
        return current().kinds.testFlag(ChoiceKind::Monitor);
    }
    [[nodiscard]] bool offersWindows() const
    {
        return current().kinds.testFlag(ChoiceKind::Window);
    }
    [[nodiscard]] bool offersApplications() const
    {
        return current().kinds.testFlag(ChoiceKind::Application);
    }
    [[nodiscard]] ItemModel<Choice> *applications()
    {
        return &m_applications;
    }
    [[nodiscard]] int applicationCount() const
    {
        return m_applications.rowCount();
    }
    [[nodiscard]] bool isAcceptReady() const
    {
        return m_isShown && m_isRead;
    }

    // The window is the one with the question.
    Q_INVOKABLE void accept(const QString &choice = {}, QQuickWindow *window = nullptr);
    Q_INVOKABLE void reject();
    Q_INVOKABLE void dismiss();

Q_SIGNALS:
    void currentChanged();
    void applicationsChanged();
    void acceptReadyChanged();

private:
    struct Entry {
        Id id = 0;
        ConsentQuestion question{};
        Callback callback{};
    };

    [[nodiscard]] ConsentQuestion current() const;
    void showNext();
    void showApplications();
    void finish(const Reply &reply);

    QList<Entry> m_entries; // The first one is on the screen when m_isShown is set.
    ItemModel<Choice> m_applications;
    TokenMaker m_makeToken;
    QTimer m_reading;
    Id m_lastId = 0;
    int m_pauses = 0;
    bool m_isShown = false;
    bool m_isRead = false;
};
} // namespace Orla
