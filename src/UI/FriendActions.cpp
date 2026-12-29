#include "FriendActions.hpp"

#include <QMenu>
#include <QMessageBox>
#include <QPointer>

#include "Core/ClientInstance.hpp"
#include "Core/RelationshipManager.hpp"
#include "UI/Dialogs/ConfirmPopup.hpp"

namespace Acheron {
namespace UI {

QList<FriendActions::Action> FriendActions::forUser(QWidget *parent, Core::ClientInstance *instance, Core::Snowflake userId, const QString &location)
{
    if (!instance || userId == instance->accountId())
        return {};
    const auto user = instance->users()->getUser(userId);
    if (user && (user->bot.valueOr(false) || user->isNonUserBot()))
        return {};

    const auto failed = [parent = QPointer<QWidget>(parent)](const Core::Result<void> &result) {
        if (result.success() || !parent)
            return;
        auto *box = new QMessageBox(QMessageBox::Warning, tr("Friends"), result.error, QMessageBox::Ok, parent);
        box->setAttribute(Qt::WA_DeleteOnClose);
        box->open();
    };
    const auto add = [instance = QPointer<Core::ClientInstance>(instance), userId, location, failed] {
        if (instance)
            instance->discord()->addFriend(userId, location, failed);
    };
    const auto remove = [instance = QPointer<Core::ClientInstance>(instance), userId, failed] {
        if (instance)
            instance->discord()->removeRelationship(userId, failed);
    };

    const auto relationship = instance->relationships()->getRelationship(userId);
    switch (relationship ? relationship->type.get() : Discord::RelationshipType::NONE) {
    case Discord::RelationshipType::INCOMING_REQUEST:
        return { { tr("Accept Friend Request"), add }, { tr("Ignore Friend Request"), remove } };
    case Discord::RelationshipType::OUTGOING_REQUEST:
        return { { tr("Cancel Friend Request"), remove } };
    case Discord::RelationshipType::FRIEND: {
        const QString name = instance->users()->getDisplayName(userId);
        return { { tr("Remove Friend"), [parent = QPointer<QWidget>(parent), name, remove] {
                      if (!parent)
                          return;
                      auto *popup = new ConfirmPopup(tr("Remove Friend"), tr("Are you sure you want to remove <b>%1</b> from your friends?").arg(name.toHtmlEscaped()), tr("Remove Friend"), parent);
                      popup->setAttribute(Qt::WA_DeleteOnClose);
                      QObject::connect(popup, &QDialog::accepted, popup, remove);
                      popup->open();
                  } } };
    }
    case Discord::RelationshipType::BLOCKED:
        return {};
    default:
        return { { tr("Add Friend"), add } };
    }
}

void FriendActions::addUserActions(QMenu *menu, QWidget *parent, Core::ClientInstance *instance, Core::Snowflake userId)
{
    for (const Action &action : forUser(parent, instance, userId, QStringLiteral("ContextMenu")))
        QObject::connect(menu->addAction(action.label), &QAction::triggered, parent, action.run);
}

} // namespace UI
} // namespace Acheron
