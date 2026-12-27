#include "login_conversation.h"

#include <QJsonArray>
#include <QLoggingCategory>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcConversation, "orla.login.conversation")

namespace Orla
{
LoginConversation::LoginConversation(const QString &socket, QObject *parent) : QObject(parent)
{
    connect(&m_greetd, &GreetdClient::answered, this, &LoginConversation::hear);
    connect(&m_greetd, &GreetdClient::opened, this, [this] {
        if (std::exchange(m_beginsAgain, false)) {
            startAuthenticating();
        }
    });
    connect(&m_greetd, &GreetdClient::broken, this, &LoginConversation::broken);
    m_greetd.open(socket);
}

LoginConversation::LoginConversation(QObject *parent) : LoginConversation(qEnvironmentVariable("GREETD_SOCK"), parent)
{
}

void LoginConversation::setUser(const QString &user)
{
    if (user != m_user) {
        stopAuthenticating();
        m_user = user;
        Q_EMIT userChanged();
    }
}

void LoginConversation::startAuthenticating()
{
    if (m_user.isEmpty() && m_nameQuestion.isEmpty()) {
        return;
    }
    if (!m_greetd.isOpen() || m_stage == Leaving || m_isLeaving) {
        m_beginsAgain = true;
        return;
    }
    if (m_stage != Idle) {
        return;
    }
    m_hasFailed = false;
    m_prompt.clear();
    m_promptForSecret.clear();
    m_infoMessage.clear();
    m_errorMessage.clear();
    if (m_user.isEmpty()) {
        m_stage = Naming;
        m_prompt = m_nameQuestion;
        Q_EMIT promptChanged();
    } else {
        begin(m_user);
    }
}

void LoginConversation::begin(const QString &name)
{
    m_stage = Beginning;
    m_name = name;
    Q_EMIT nameChanged();
    m_greetd.send({{u"type"_s, u"create_session"_s}, {u"username"_s, name}});
}

void LoginConversation::stopAuthenticating()
{
    m_beginsAgain = false;
    switch (m_stage) {
    case Beginning:
    case Answering:
        m_isLeaving = true;
        return;
    case Asked:
    case Known:
        cancel();
        return;
    case Naming:
        m_stage = Idle;
        return;
    case Idle:
    case Entering:
    case Leaving:
        return;
    }
}

void LoginConversation::respond(const QString &answer)
{
    if (m_stage == Naming) {
        const QString name = answer.trimmed();
        if (name.isEmpty()) {
            m_stage = Idle;
            Q_EMIT failed(0);
        } else {
            begin(name);
        }
        return;
    }
    if (m_stage != Asked) {
        return;
    }
    m_stage = Answering;
    m_greetd.send({{u"type"_s, u"post_auth_message_response"_s}, {u"response"_s, answer}});
}

void LoginConversation::enter(const QStringList &command, const QStringList &environment)
{
    if (m_stage != Known) {
        Q_EMIT refused();
        return;
    }
    if (command.isEmpty()) {
        refuse();
        return;
    }
    m_stage = Entering;
    m_greetd.send({{u"type"_s, u"start_session"_s},
                   {u"cmd"_s, QJsonArray::fromStringList(command)},
                   {u"env"_s, QJsonArray::fromStringList(environment)}});
}

void LoginConversation::cancel()
{
    m_stage = Leaving;
    m_isLeaving = false;
    m_greetd.send({{u"type"_s, u"cancel_session"_s}});
}

void LoginConversation::hear(const QJsonObject &message)
{
    const QString type = message[u"type"_s].toString();
    if (m_stage == Leaving) {
        // Whatever it says, there is no login there any more.
        m_stage = Idle;
        if (std::exchange(m_hasFailed, false)) {
            Q_EMIT failed(0);
        }
        if (std::exchange(m_beginsAgain, false)) {
            startAuthenticating();
        }
        return;
    }
    if (m_isLeaving) {
        cancel();
        return;
    }
    if (type == "auth_message"_L1 && (m_stage == Beginning || m_stage == Answering)) {
        ask(message);
        return;
    }
    if (type == "success"_L1 && m_stage == Entering) {
        Q_EMIT entered();
        return;
    }
    if (type == "success"_L1 && (m_stage == Beginning || m_stage == Answering)) {
        m_stage = Known;
        Q_EMIT succeeded();
        return;
    }
    const bool isWrongAnswer = message[u"error_type"_s] == "auth_error"_L1;
    if (!isWrongAnswer) {
        // The description is for a record, in the language of whoever wrote greetd.
        qCWarning(lcConversation) << "greetd:" << type << message[u"description"_s].toString().left(longestText);
    }
    if (m_stage == Entering) {
        refuse();
        return;
    }
    m_hasFailed = true;
    cancel();
}

void LoginConversation::refuse()
{
    m_errorMessage = m_refusal;
    Q_EMIT errorMessageChanged();
    Q_EMIT refused();
    m_hasFailed = true;
    cancel();
}

void LoginConversation::ask(const QJsonObject &message)
{
    const QString kind = message[u"auth_message_type"_s].toString();
    const QString text = message[u"auth_message"_s].toString().simplified().left(longestText);
    if (kind == "secret"_L1 || kind == "visible"_L1) {
        m_stage = Asked;
        // An empty question is still one.
        const QString question = text.isEmpty() ? u":"_s : text;
        if (kind == "secret"_L1) {
            m_promptForSecret = question;
            Q_EMIT promptForSecretChanged();
        } else {
            m_prompt = question;
            Q_EMIT promptChanged();
        }
        return;
    }
    if (kind == "error"_L1) {
        m_errorMessage = text;
        Q_EMIT errorMessageChanged();
    } else {
        m_infoMessage = text;
        Q_EMIT infoMessageChanged();
    }
    // It waits for an answer also to what is not a question.
    m_stage = Answering;
    m_greetd.send({{u"type"_s, u"post_auth_message_response"_s}});
}
} // namespace Orla
