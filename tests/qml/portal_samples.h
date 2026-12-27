#pragma once

#include "../unit/fake_workspace.h"
#include "active_share.h"
#include "choices.h"
#include "consent_queue.h"

using namespace Qt::StringLiterals;

// The real questions and choices of the portals, with an invented compositor, and what was answered.
class PortalSamples : public QObject
{
    Q_OBJECT
    Q_PROPERTY(Orla::ConsentQueue *consent READ consent CONSTANT)
    Q_PROPERTY(Orla::Choices *choices READ choices CONSTANT)
    Q_PROPERTY(QStringList answers MEMBER m_answers NOTIFY answered)

public:
    explicit PortalSamples(QObject *parent) : QObject(parent)
    {
        m_choices.setMonitors(
            {{.id = u"DP-1"_s, .kind = Orla::ChoiceKind::Monitor, .name = u"DP-1"_s, .detail = u"1440 × 900"_s}});
    }

    [[nodiscard]] Orla::ConsentQueue *consent()
    {
        return &m_consent;
    }
    [[nodiscard]] Orla::Choices *choices()
    {
        return &m_choices;
    }

    // "kinds" has the names of what can be chosen.
    Q_INVOKABLE void ask(const QStringList &kinds)
    {
        Orla::ConsentQuestion question{.title = u"“Reuniões” quer mostrar a tela"_s,
                                       .body = u"Escolha o que será mostrado."_s,
                                       .acceptText = u"Compartilhar"_s,
                                       .rejectText = u"Cancelar"_s};
        question.kinds.setFlag(Orla::ChoiceKind::Monitor, kinds.contains("monitors"_L1));
        question.kinds.setFlag(Orla::ChoiceKind::Window, kinds.contains("windows"_L1));
        question.kinds.setFlag(Orla::ChoiceKind::Application, kinds.contains("applications"_L1));
        m_last = m_consent.ask(question, [this](const Orla::ConsentQueue::Reply &reply) {
            const QStringList names{u"accepted"_s, u"rejected"_s, u"dismissed"_s, u"withdrawn"_s};
            m_answers.append((names.at(static_cast<int>(reply.answer)) + u' ' + reply.choice).trimmed());
            Q_EMIT answered();
        });
    }
    Q_INVOKABLE void offer(int applications)
    {
        QList<Orla::Choice> all;
        for (int i = 0; i < applications; ++i) {
            all.append({.id = u"app%1"_s.arg(i),
                        .kind = Orla::ChoiceKind::Application,
                        .name = u"Aplicativo %1"_s.arg(i),
                        .icon = u"none"_s});
        }
        m_consent.setApplications(m_last, all);
    }
    // Titles are written by applications.
    Q_INVOKABLE void openWindows(int count)
    {
        m_workspace.open.clear();
        for (int i = 0; i < count; ++i) {
            m_workspace.open.append(
                {.id = QString::number(i), .application = u"app"_s, .title = u"<b>Janela</b> %1"_s.arg(i)});
        }
        Q_EMIT m_workspace.changed();
    }
    Q_INVOKABLE void closeWindow(const QString &id)
    {
        m_workspace.open.removeIf([&id](const Orla::WindowInfo &one) { return one.id == id; });
        Q_EMIT m_workspace.changed();
    }
    Q_INVOKABLE [[nodiscard]] Orla::ActiveShare share(const QString &application, const QString &source) const
    {
        return {.id = u"share"_s, .application = application, .source = source};
    }
    Q_INVOKABLE void reset()
    {
        while (m_consent.isActive()) {
            m_consent.dismiss();
        }
        openWindows(0);
        m_answers.clear();
    }

Q_SIGNALS:
    void answered();

private:
    FakeWorkspace m_workspace;
    Orla::AppCatalog m_catalog;
    Orla::Choices m_choices{m_workspace, m_catalog};
    Orla::ConsentQueue m_consent{std::chrono::milliseconds(0)};
    Orla::ConsentQueue::Id m_last = 0;
    QStringList m_answers;
};
