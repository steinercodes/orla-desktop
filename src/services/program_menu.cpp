#include "program_menu.h"

#include "notice_text.h"
#include "pending_call.h"

#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QDateTime>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto interface = "com.canonical.dbusmenu"_L1;
constexpr int longestLabel = 80;
constexpr int patience = 3000; // Milliseconds.

struct Line {
    int id = 0;
    QVariantMap properties{};
    QVariantList inside{};
};

const QDBusArgument &operator>>(const QDBusArgument &argument, Line &line)
{
    argument.beginStructure();
    argument >> line.id >> line.properties >> line.inside;
    argument.endStructure();
    return argument; // As Qt declares it. NOLINT(bugprone-return-const-ref-from-parameter)
}

// Only when it really is one, because any program can answer anything.
std::optional<Line> lineOf(const QVariant &value)
{
    const auto argument = value.value<QDBusArgument>();
    if (argument.currentSignature() != "(ia{sv}av)"_L1) {
        return std::nullopt;
    }
    Line line;
    argument >> line;
    return line;
}

// "_File" has a letter for the keyboard, and "__" is a line under the text.
QString withoutMarks(const QString &label)
{
    QString text;
    text.reserve(label.size());
    bool isMark = false;
    for (const QChar letter : label) {
        isMark = letter == u'_' && !isMark;
        if (!isMark) {
            text.append(letter);
        }
    }
    return plainNoticeLine(text, longestLabel);
}

QVariantMap describe(const Line &line)
{
    const QVariantMap &known = line.properties;
    if (known.value(u"type"_s) == "separator"_L1) {
        return {{u"separator"_s, true}};
    }
    QVariantMap shown{{u"id"_s, line.id},
                      {u"label"_s, withoutMarks(known.value(u"label"_s).toString())},
                      {u"disabled"_s, !known.value(u"enabled"_s, true).toBool()},
                      {u"inside"_s, known.value(u"children-display"_s) == "submenu"_L1}};
    if (const QString kind = known.value(u"toggle-type"_s).toString(); !kind.isEmpty()) {
        shown.insert(u"checked"_s, known.value(u"toggle-state"_s).toInt() == 1);
    }
    return shown;
}
} // namespace

ProgramMenu::ProgramMenu(QDBusConnection bus, QObject *parent) : QObject(parent), m_bus(std::move(bus)) {}

QDBusPendingCall ProgramMenu::call(const QString &method, const QVariantList &arguments, int milliseconds) const
{
    QDBusMessage message = QDBusMessage::createMethodCall(m_service, m_path, interface, method);
    message.setArguments(arguments);
    message.setAutoStartService(false);
    return m_bus.asyncCall(message, milliseconds);
}

void ProgramMenu::open(const QString &service, const QString &path)
{
    leave();
    m_service = service;
    m_path = path;
    m_levels = {{}};
    ask();
}

void ProgramMenu::enter(int line, const QString &name)
{
    if (!m_levels.isEmpty() && m_levels.size() < deepest) {
        m_levels.append({.line = line, .name = name});
        ask();
    }
}

void ProgramMenu::back()
{
    if (m_levels.size() > 1) {
        tell(m_levels.takeLast().line, u"closed"_s);
        ask();
    }
}

void ProgramMenu::ask()
{
    const int question = ++m_question;
    const Level level = m_levels.constLast();
    // Many programs fill a menu only now. What this answers does not matter, and some do not have it.
    whenAnswered(
        call(u"AboutToShow"_s, {level.line}, patience), this, [this, question, level](const QDBusPendingCall &) {
            if (question != m_question) {
                return;
            }
            const QStringList wanted{u"type"_s,        u"label"_s,        u"enabled"_s,         u"visible"_s,
                                     u"toggle-type"_s, u"toggle-state"_s, u"children-display"_s};
            whenAnswered(call(u"GetLayout"_s, {level.line, 1, wanted}, patience), this,
                         [this, question, level](const QDBusPendingCall &answer) {
                             if (question != m_question) {
                                 return;
                             }
                             const auto all =
                                 answer.isError() ? std::nullopt : lineOf(answer.reply().arguments().value(1));
                             QVariantList lines;
                             for (const QVariant &one : all ? all->inside : QVariantList()) {
                                 if (lines.size() >= most) {
                                     break;
                                 }
                                 const auto line = lineOf(one);
                                 if (!line || !line->properties.value(u"visible"_s, true).toBool()) {
                                     continue;
                                 }
                                 const QVariantMap shown = describe(*line);
                                 const bool divides = shown.contains(u"separator"_s);
                                 // One is enough between two groups, and none before the first one.
                                 if (divides ? !lines.isEmpty() && !lines.constLast().toMap().contains(u"separator"_s)
                                             : !shown.value(u"label"_s).toString().isEmpty()) {
                                     lines.append(shown);
                                 }
                             }
                             if (!lines.isEmpty() && lines.constLast().toMap().contains(u"separator"_s)) {
                                 lines.removeLast();
                             }
                             if (lines.isEmpty()) {
                                 leave();
                                 Q_EMIT failed();
                                 return;
                             }
                             tell(level.line, u"opened"_s);
                             Q_EMIT shown(level.name, lines);
                         });
        });
}

void ProgramMenu::choose(int line)
{
    tell(line, u"clicked"_s);
}

void ProgramMenu::leave()
{
    ++m_question;
    for (; !m_levels.isEmpty(); m_levels.removeLast()) {
        tell(m_levels.constLast().line, u"closed"_s);
    }
}

void ProgramMenu::tell(int line, const QString &event)
{
    (void)call(
        u"Event"_s,
        {line, event, QVariant::fromValue(QDBusVariant(0)), static_cast<uint>(QDateTime::currentSecsSinceEpoch())},
        patience);
}
} // namespace Orla
