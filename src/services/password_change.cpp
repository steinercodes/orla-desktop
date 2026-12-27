#include "password_change.h"

#include "power_actions.h"

#include <QLoggingCategory>
#include <QQmlEngine>
#include <QRegularExpression>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcPassword, "orla.password")

namespace Orla
{
namespace
{
constexpr int patience = 20'000;        // Milliseconds.
constexpr qsizetype longestTalk = 8192; // Of a program that behaves.

QRegularExpression words(const QString &pattern)
{
    return QRegularExpression(pattern, QRegularExpression::CaseInsensitiveOption);
}

// What the libraries of passwords say in English: pam_unix, pam_pwquality and pam_pwhistory.
PasswordChange::Result reasonIn(const QString &line)
{
    static const QList<std::pair<QRegularExpression, PasswordChange::Result>> reasons{
        {words(u"wait longer|too soon|minimum age"_s), PasswordChange::TooSoon},
        {words(u"longer password|too short|shorter than|at least \\d+ character"_s), PasswordChange::TooShort},
        {words(u"unchanged from|same as the old|already used|already been used|too similar"_s),
         PasswordChange::TheSame},
        {words(u"BAD PASSWORD|too simple|too weak|palindrome|dictionary|contains the user name|not enough"_s),
         PasswordChange::TooSimple},
        {words(u"authentication (token manipulation error|failure|information cannot)|incorrect password"_s),
         PasswordChange::WrongPassword},
    };
    for (const auto &[pattern, reason] : reasons) {
        if (pattern.match(line).hasMatch()) {
            return reason;
        }
    }
    return PasswordChange::Failed;
}

bool isWritable(const QString &password)
{
    return !password.isEmpty() && password.toUtf8().size() <= PasswordChange::longest &&
           std::ranges::none_of(password, [](QChar letter) { return letter.category() == QChar::Other_Control; });
}

QString programOfTheSystem()
{
    // The one of the system belongs to the accounts of this computer: only a real session of Orla talks to it.
    if (qEnvironmentVariable("ORLA_SERVICE_MODE") == "mock"_L1) {
        return qEnvironmentVariable("ORLA_PASSWORD_PROGRAM");
    }
    return PowerActions::isAllowed() ? u"/usr/bin/passwd"_s : QString();
}
} // namespace

PasswordChange::PasswordChange(QString program, QObject *parent) : QObject(parent), m_program(std::move(program))
{
    m_silence.setSingleShot(true);
    m_silence.setInterval(patience);
    connect(&m_silence, &QTimer::timeout, this, [this] {
        qCWarning(lcPassword) << "The program of the system does not answer";
        end(Failed);
    });
}

PasswordChange::~PasswordChange()
{
    end(Failed);
}

PasswordChange *PasswordChange::create(QQmlEngine *engine, QJSEngine *)
{
    return new PasswordChange(programOfTheSystem(), engine);
}

void PasswordChange::change(const QString &present, const QString &next)
{
    if (isBusy()) {
        return;
    }
    // An account without a password has nothing to tell first.
    if (!isAvailable() || (!present.isEmpty() && !isWritable(present)) || !isWritable(next)) {
        Q_EMIT finished(Failed);
        return;
    }
    m_present = present;
    m_next = next;
    m_heard.clear();
    m_reason = Failed;
    m_presentAnswers = m_newAnswers = 0;
    m_talk = new QProcess(this);
    // Its questions in a known language, and nothing else from this program.
    QProcessEnvironment environment;
    environment.insert(u"LC_ALL"_s, u"C.UTF-8"_s);
    environment.insert(u"PATH"_s, u"/usr/bin"_s);
    m_talk->setProcessEnvironment(environment);
    m_talk->setProcessChannelMode(QProcess::MergedChannels);
    connect(m_talk, &QProcess::readyRead, this, &PasswordChange::hear);
    connect(m_talk, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            end(Failed);
        }
    });
    connect(m_talk, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        hear();
        if (m_talk != nullptr) {
            end(status == QProcess::NormalExit && code == 0 ? Changed : refusal());
        }
    });
    m_talk->start(m_program, QStringList());
    m_silence.start();
    Q_EMIT busyChanged();
}

void PasswordChange::hear()
{
    if (m_talk == nullptr) {
        return;
    }
    m_heard += m_talk->readAll();
    m_silence.start();
    if (m_heard.size() > longestTalk) {
        end(Failed);
        return;
    }
    // A message ends its line, and a question waits in it.
    for (qsizetype i = m_heard.indexOf('\n'); i >= 0; i = m_heard.indexOf('\n')) {
        if (m_reason == Failed) {
            m_reason = reasonIn(QString::fromUtf8(m_heard.first(i))); // The next ones only say that it is over.
        }
        m_heard.remove(0, i + 1);
    }
    if (m_heard.endsWith(": ")) {
        const QString question = QString::fromUtf8(std::exchange(m_heard, {}));
        answer(question);
    }
}

void PasswordChange::answer(const QString &question)
{
    static const QRegularExpression present = words(u"current|\\(current\\)|old password"_s);
    static const QRegularExpression next = words(u"new .*password"_s);
    static const QRegularExpression again = words(u"retype|re-enter|again"_s);
    QString text;
    if (again.match(question).hasMatch()) {
        text = m_next;
    } else if (next.match(question).hasMatch()) {
        if (++m_newAnswers > 1) {
            // It wants another one, because this one was not good.
            end(refusal());
            return;
        }
        text = m_next;
    } else if (present.match(question).hasMatch()) {
        ++m_presentAnswers;
        if (m_present.isEmpty()) {
            end(WrongPassword);
            return;
        }
        text = m_present;
    } else {
        qCWarning(lcPassword) << "The program of the system asks something that is not known";
        end(Failed);
        return;
    }
    QByteArray line = text.toUtf8() + '\n';
    m_talk->write(line);
    line.fill('\0');
}

PasswordChange::Result PasswordChange::refusal() const
{
    if (m_newAnswers == 0) {
        // It ended right after the present one.
        return m_reason == Failed && m_presentAnswers > 0 ? WrongPassword : m_reason;
    }
    if (m_reason == WrongPassword) {
        return Failed; // That is also what it says when it could not store the new one.
    }
    return m_reason == Failed && m_newAnswers > 1 ? TooSimple : m_reason;
}

void PasswordChange::end(Result result)
{
    if (m_talk == nullptr) {
        return;
    }
    m_silence.stop();
    m_present.clear();
    m_next.clear();
    m_heard.clear();
    QProcess *talk = std::exchange(m_talk, nullptr);
    talk->disconnect(this);
    if (talk->state() == QProcess::NotRunning) {
        talk->deleteLater();
    } else {
        // It runs as the administrator, so it cannot be stopped. Without an input it ends by itself.
        talk->setParent(nullptr);
        connect(talk, &QProcess::finished, talk, &QObject::deleteLater);
        talk->closeWriteChannel();
        talk->kill();
    }
    Q_EMIT busyChanged();
    Q_EMIT finished(result);
}
} // namespace Orla
