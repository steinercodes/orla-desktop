#pragma once

#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// Changes the password of the person who runs this program. It is a conversation with the program of the system that
// does it, which knows the present one, the rules for a new one, and who else has to hear about it. Both passwords only
// go through its input: never in an argument, in the environment, in a file or in a record.
class PasswordChange : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool available READ isAvailable CONSTANT)
    Q_PROPERTY(bool busy READ isBusy NOTIFY busyChanged)

public:
    enum Result : quint8 { Changed, WrongPassword, TooShort, TooSimple, TheSame, TooSoon, Failed };
    Q_ENUM(Result)

    static constexpr int longest = 500; // The library of the system reads no more than 512.

    // An empty program when there is none to talk to.
    explicit PasswordChange(QString program, QObject *parent = nullptr);
    ~PasswordChange() override;
    static PasswordChange *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isAvailable() const
    {
        return !m_program.isEmpty();
    }
    [[nodiscard]] bool isBusy() const
    {
        return m_talk != nullptr;
    }
    // How long a silence can be. The system makes somebody wait after a wrong password.
    void setPatience(int milliseconds)
    {
        m_silence.setInterval(milliseconds);
    }

    Q_INVOKABLE void change(const QString &present, const QString &next);

Q_SIGNALS:
    void busyChanged();
    void finished(Orla::PasswordChange::Result result);

private:
    void hear();
    void answer(const QString &question);
    [[nodiscard]] Result refusal() const;
    void end(Result result);

    QString m_program;
    QProcess *m_talk = nullptr;
    QTimer m_silence;
    QByteArray m_heard;
    QString m_present;
    QString m_next;
    Result m_reason = Failed;
    int m_presentAnswers = 0;
    int m_newAnswers = 0;
};
} // namespace Orla
