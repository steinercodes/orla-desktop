#include "file_chooser_portal.h"

#include "notice_text.h"
#include "requests.h"

#include <QDBusConnection>
#include <QDBusMetaType>
#include <QDBusServiceWatcher>
#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr int longestText = 120;
constexpr int longestButton = 40;
constexpr int longestRule = 200;
constexpr qsizetype mostFilters = 100;
constexpr qsizetype mostRules = 1000;
constexpr qsizetype mostOptions = 20;
constexpr qsizetype mostValues = 100;
constexpr qsizetype mostFiles = 1000;

// Only of the type that the interface says. Anything else is as if it was not there.
template <typename Value>
Value read(const QVariantMap &options, const QString &name, const char *signature)
{
    const QVariant given = options.value(name);
    if (given.metaType() != QMetaType::fromType<QDBusArgument>()) {
        return given.metaType() == QMetaType::fromType<Value>() ? given.value<Value>() : Value();
    }
    const auto argument = given.value<QDBusArgument>();
    return argument.currentSignature() == QLatin1StringView(signature) ? qdbus_cast<Value>(argument) : Value();
}

// Paths come as bytes with a zero at the end.
QString pathOf(QByteArray bytes)
{
    if (const qsizetype end = bytes.indexOf('\0'); end >= 0) {
        bytes.truncate(end);
    }
    return QFile::decodeName(bytes);
}

QUrl folderOf(const QString &path)
{
    const QFileInfo folder(path);
    return folder.isAbsolute() && folder.isDir() ? QUrl::fromLocalFile(QDir::cleanPath(path)) : QUrl();
}

FileFilter filterOf(const PortalFilter &given)
{
    FileFilter filter{.name = plainNoticeLine(given.name, longestText)};
    for (const PortalFilterRule &rule : given.rules.first(std::min(given.rules.size(), mostRules))) {
        if (rule.kind <= 1 && !rule.text.isEmpty() && rule.text.size() <= longestRule) {
            (rule.kind == 0 ? filter.patterns : filter.types).append(rule.text);
        }
    }
    return filter;
}

bool isSame(const PortalFilter &one, const PortalFilter &other)
{
    return one.name == other.name &&
           std::ranges::equal(one.rules, other.rules, [](const PortalFilterRule &a, const PortalFilterRule &b) {
               return a.kind == b.kind && a.text == b.text;
           });
}

FileOption optionOf(const PortalOption &given)
{
    FileOption option{.id = given.id, .label = plainNoticeLine(given.label, longestText), .value = given.value};
    for (const PortalPair &value : given.values.first(std::min(given.values.size(), mostValues))) {
        option.values.append(value.id);
        option.labels.append(plainNoticeLine(value.text, longestText));
    }
    if (option.values.isEmpty()) {
        option.value = given.value == "true"_L1 ? u"true"_s : u"false"_s;
    } else if (!option.values.contains(option.value)) {
        option.value = option.values.constFirst();
    }
    return option;
}

// GTK marks the letter of a shortcut with one of these, and writes two for a real one.
QString withoutMark(QString text)
{
    text.replace(u"__"_s, u"\x1f"_s).remove(u'_').replace(u'\x1f', u'_');
    return text;
}
} // namespace

QDBusArgument &operator<<(QDBusArgument &argument, const PortalFilterRule &rule)
{
    argument.beginStructure();
    argument << rule.kind << rule.text;
    argument.endStructure();
    return argument;
}
const QDBusArgument &operator>>(const QDBusArgument &argument, PortalFilterRule &rule)
{
    argument.beginStructure();
    argument >> rule.kind >> rule.text;
    argument.endStructure();
    return argument; // As Qt declares it. NOLINT(bugprone-return-const-ref-from-parameter)
}
QDBusArgument &operator<<(QDBusArgument &argument, const PortalFilter &filter)
{
    argument.beginStructure();
    argument << filter.name << filter.rules;
    argument.endStructure();
    return argument;
}
const QDBusArgument &operator>>(const QDBusArgument &argument, PortalFilter &filter)
{
    argument.beginStructure();
    argument >> filter.name >> filter.rules;
    argument.endStructure();
    return argument; // NOLINT(bugprone-return-const-ref-from-parameter)
}
QDBusArgument &operator<<(QDBusArgument &argument, const PortalPair &pair)
{
    argument.beginStructure();
    argument << pair.id << pair.text;
    argument.endStructure();
    return argument;
}
const QDBusArgument &operator>>(const QDBusArgument &argument, PortalPair &pair)
{
    argument.beginStructure();
    argument >> pair.id >> pair.text;
    argument.endStructure();
    return argument; // NOLINT(bugprone-return-const-ref-from-parameter)
}
QDBusArgument &operator<<(QDBusArgument &argument, const PortalOption &option)
{
    argument.beginStructure();
    argument << option.id << option.label << option.values << option.value;
    argument.endStructure();
    return argument;
}
const QDBusArgument &operator>>(const QDBusArgument &argument, PortalOption &option)
{
    argument.beginStructure();
    argument >> option.id >> option.label >> option.values >> option.value;
    argument.endStructure();
    return argument; // NOLINT(bugprone-return-const-ref-from-parameter)
}

FileChooserPortal::FileChooserPortal(const Choices &choices, LastFolders &folders, Opener show, QObject *parent)
    : QDBusAbstractAdaptor(parent), m_choices(choices), m_folders(folders), m_show(std::move(show))
{
    qDBusRegisterMetaType<PortalFilterRule>();
    qDBusRegisterMetaType<QList<PortalFilterRule>>();
    qDBusRegisterMetaType<PortalFilter>();
    qDBusRegisterMetaType<QList<PortalFilter>>();
    qDBusRegisterMetaType<PortalPair>();
    qDBusRegisterMetaType<QList<PortalPair>>();
    qDBusRegisterMetaType<PortalOption>();
    qDBusRegisterMetaType<QList<PortalOption>>();
    // Nobody would get the answer.
    auto *service = new QDBusServiceWatcher(u"org.freedesktop.portal.Desktop"_s, QDBusConnection::sessionBus(),
                                            QDBusServiceWatcher::WatchForUnregistration, this);
    connect(service, &QDBusServiceWatcher::serviceUnregistered, this, [this] {
        const QList<Open> open = m_open;
        for (const Open &one : open) {
            one.choice->cancel();
        }
    });
}

bool FileChooserPortal::isTooMuch(const QString &application) const
{
    return m_open.size() >= most || std::ranges::count(m_open, application, &Open::application) >= mostOfOne;
}

void FileChooserPortal::OpenFile(const QDBusObjectPath &handle, const QString &application, const QString &parentWindow,
                                 const QString &title, const QVariantMap &options, const QDBusMessage &message,
                                 uint & /*response*/, QVariantMap & /*results*/)
{
    const bool isFolder = options.value(u"directory"_s).toBool();
    ask({handle, application, parentWindow, message},
        {.kind = isFolder ? u"folder"_s : u"file"_s,
         .several = options.value(u"multiple"_s).toBool(),
         .title = title.isEmpty() ? isFolder ? tr("Choose a folder") : tr("Choose a file") : title},
        options);
}

void FileChooserPortal::SaveFile(const QDBusObjectPath &handle, const QString &application, const QString &parentWindow,
                                 const QString &title, const QVariantMap &options, const QDBusMessage &message,
                                 uint & /*response*/, QVariantMap & /*results*/)
{
    FileRequest request{.kind = u"save"_s, .title = title.isEmpty() ? tr("Save a file") : title};
    request.name = options.value(u"current_name"_s).toString();
    // One that the program already has open.
    const QFileInfo current(pathOf(read<QByteArray>(options, u"current_file"_s, "ay")));
    if (!current.fileName().isEmpty() && current.isAbsolute()) {
        request.folder = folderOf(current.path());
        request.name = request.name.isEmpty() ? current.fileName() : request.name;
    }
    ask({handle, application, parentWindow, message}, request, options);
}

void FileChooserPortal::SaveFiles(const QDBusObjectPath &handle, const QString &application,
                                  const QString &parentWindow, const QString &title, const QVariantMap &options,
                                  const QDBusMessage &message, uint & /*response*/, QVariantMap & /*results*/)
{
    FileRequest request{.kind = u"saveIn"_s, .title = title.isEmpty() ? tr("Save the files in a folder") : title};
    const auto names = read<QByteArrayList>(options, u"files"_s, "aay");
    for (const QByteArray &name : names.first(std::min(names.size(), mostFiles + 1))) {
        request.names.append(pathOf(name));
    }
    ask({handle, application, parentWindow, message}, request, options);
}

void FileChooserPortal::ask(const Asked &asked, FileRequest request, const QVariantMap &options)
{
    auto *call = new PortalRequest(asked.handle, asked.message, this);
    // With fewer names than it has files, the application would not know which ones they are of.
    if (isTooMuch(asked.application) || request.names.size() > mostFiles) {
        call->reply(PortalResponse::Failed);
        return;
    }
    // Who asks is known by the portal service, and comes first. The rest is what the application says.
    request.title = tr("%1: %2").arg(m_choices.nameOf(asked.application), plainNoticeLine(request.title, longestText));
    request.acceptText = plainNoticeLine(withoutMark(options.value(u"accept_label"_s).toString()), longestButton);
    if (const QUrl folder = folderOf(pathOf(read<QByteArray>(options, u"current_folder"_s, "ay"))); !folder.isEmpty()) {
        request.folder = folder;
    }
    if (request.folder.isEmpty()) {
        request.folder = m_folders.of(asked.application);
    }

    auto filters = read<QList<PortalFilter>>(options, u"filters"_s, "a(sa(us))");
    filters.resize(std::min(filters.size(), mostFilters));
    if (options.contains(u"current_filter"_s)) {
        const auto current = read<PortalFilter>(options, u"current_filter"_s, "(sa(us))");
        const auto place = std::ranges::find_if(filters, [&](const PortalFilter &one) { return isSame(one, current); });
        // Without a list, it is the only one.
        if (filters.isEmpty() && !current.rules.isEmpty()) {
            filters.append(current);
        } else if (place != filters.end()) {
            request.filter = static_cast<int>(place - filters.begin());
        }
    }
    for (const PortalFilter &filter : std::as_const(filters)) {
        request.filters.append(filterOf(filter));
    }
    const auto more = read<QList<PortalOption>>(options, u"choices"_s, "a(ssa(ss)s)");
    for (const PortalOption &option : more.first(std::min(more.size(), mostOptions))) {
        request.options.append(optionOf(option));
    }

    auto *choice = new FileChoice;
    choice->setRequest(request);
    connect(choice, &FileChoice::chosen, call,
            [this, call, choice, filters, application = asked.application](const QList<QUrl> &files) {
                QStringList addresses;
                for (const QUrl &file : files) {
                    addresses.append(QString::fromLatin1(file.toEncoded()));
                }
                QVariantMap results{{u"uris"_s, addresses}, {u"writable"_s, true}};
                if (!filters.isEmpty()) {
                    results.insert(u"current_filter"_s, QVariant::fromValue(filters.value(choice->filterIndex())));
                }
                QList<PortalPair> answers;
                const QList<FileOption> given = choice->options();
                for (const FileOption &option : given) {
                    answers.append({.id = option.id, .text = option.value});
                }
                if (!answers.isEmpty()) {
                    results.insert(u"choices"_s, QVariant::fromValue(answers));
                }
                m_folders.remember(application, choice->folder());
                call->reply(PortalResponse::Success, results);
            });
    connect(choice, &FileChoice::canceled, call, [call] { call->reply(PortalResponse::Cancelled); });
    // The application gave up, or is gone: the window goes away.
    connect(call, &PortalRequest::closed, choice, &FileChoice::cancel);
    m_open.append({.application = asked.application, .choice = choice});
    connect(choice, &QObject::destroyed, this,
            [this, choice] { m_open.removeIf([choice](const Open &one) { return one.choice == choice; }); });
    if (!m_show(choice, asked.parentWindow)) {
        delete choice;
        call->reply(PortalResponse::Failed);
    }
}
} // namespace Orla
