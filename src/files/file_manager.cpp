#include "file_manager.h"

#include "activation_token.h"
#include "default_applications.h"
#include "pending_call.h"

#include <QDBusMessage>

using namespace Qt::StringLiterals;

namespace Orla
{
void FileManager::show(const QList<QUrl> &files, QWindow *from)
{
    ask(u"ShowItems"_s, files, from);
}

void FileManager::showProperties(const QList<QUrl> &files, QWindow *from)
{
    ask(u"ShowItemProperties"_s, files, from);
}

void FileManager::ask(const QString &method, const QList<QUrl> &files, QWindow *from)
{
    whenActivationToken(from, folderViewer(), this, [this, method, files](const QString &token) {
        const QString service = u"org.freedesktop.FileManager1"_s;
        QDBusMessage message =
            QDBusMessage::createMethodCall(service, u"/org/freedesktop/FileManager1"_s, service, method);
        message.setArguments({QUrl::toStringList(files, QUrl::FullyEncoded), token});
        whenAnswered(m_bus.asyncCall(message), this, [this](const QDBusPendingCall &answer) {
            if (answer.isError()) {
                Q_EMIT refused();
            }
        });
    });
}
} // namespace Orla
