#include "PostTagsPopup.hpp"

#include <QDialogButtonBox>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include "Core/ClientInstance.hpp"
#include "Core/ForumManager.hpp"
#include "UI/GuildSettings/GuildSettingsPage.hpp"

namespace Acheron {
namespace UI {

namespace {

constexpr int IdRole = Qt::UserRole;
constexpr int ModeratedRole = Qt::UserRole + 1;

} // namespace

bool PostTagsPopup::isModerator(Core::ClientInstance *instance, const Discord::Channel &post)
{
    return instance->permissions()->hasChannelPermission(instance->accountId(), post.parentId.get(), Discord::Permission::MANAGE_THREADS);
}

void PostTagsPopup::addMenuAction(QMenu *menu, QWidget *dialogParent, Core::ClientInstance *instance, Core::Snowflake threadId)
{
    const Discord::Channel *post = instance ? instance->forums()->post(threadId) : nullptr;
    if (!post || !post->parentId.hasValue() || instance->forums()->availableTags(post->parentId.get()).isEmpty())
        return;
    const bool own = post->ownerId.hasValue() && post->ownerId.get() == instance->accountId();
    if (!own && !isModerator(instance, *post))
        return;
    QObject::connect(menu->addAction(tr("Edit Tags")), &QAction::triggered, instance, [dialogParent, instance, threadId] {
        if (const Discord::Channel *current = instance->forums()->post(threadId))
            (new PostTagsPopup(instance, *current, dialogParent))->open();
    });
}

PostTagsPopup::PostTagsPopup(Core::ClientInstance *instance, const Discord::Channel &post, QWidget *parent)
    : BasePopup(parent), instance(instance), post(post), moderator(isModerator(instance, post))
{
    setAttribute(Qt::WA_DeleteOnClose);

    auto *layout = new QVBoxLayout(getContainer());
    layout->setSpacing(10);
    layout->setContentsMargins(24, 24, 24, 24);

    auto *title = new QLabel(tr("Tags of %1").arg(post.name.get()), getContainer());
    title->setTextFormat(Qt::PlainText);
    title->setWordWrap(true);
    QFont titleFont = title->font();
    titleFont.setBold(true);
    titleFont.setPointSize(titleFont.pointSize() + 2);
    title->setFont(titleFont);
    layout->addWidget(title);
    layout->addWidget(new QLabel(tr("Up to %1").arg(MAX_APPLIED_TAGS), getContainer()));

    list = new QListWidget(getContainer());
    list->setMinimumSize(300, 220);
    const QList<Core::Snowflake> applied = post.appliedTags.valueOr({});
    for (const Discord::ForumTag &tag : instance->forums()->availableTags(post.parentId.get())) {
        const bool ownEmoji = !tag.emojiId.hasValue() && tag.emojiName.hasValue();
        auto *item = new QListWidgetItem(ownEmoji ? QStringLiteral("%1 %2").arg(tag.emojiName.get(), tag.name.get()) : tag.name.get(), list);
        item->setData(IdRole, QVariant::fromValue<quint64>(tag.id.get()));
        item->setData(ModeratedRole, tag.moderated.valueOr(false));
        item->setCheckState(applied.contains(tag.id.get()) ? Qt::Checked : Qt::Unchecked);
        if (tag.moderated.valueOr(false) && !moderator)
            item->setToolTip(tr("Only moderators can apply this tag"));
    }
    updateAvailable();
    layout->addWidget(list);

    auto *buttons = new QDialogButtonBox(getContainer());
    buttons->addButton(QDialogButtonBox::Cancel);
    buttons->addButton(tr("Save"), QDialogButtonBox::AcceptRole)->setDefault(true);
    layout->addWidget(buttons);

    connect(list, &QListWidget::itemChanged, this, &PostTagsPopup::updateAvailable);
    connect(buttons, &QDialogButtonBox::accepted, this, &PostTagsPopup::save);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

QList<Core::Snowflake> PostTagsPopup::chosen() const
{
    QList<Core::Snowflake> ids;
    for (int row = 0; row < list->count(); row++) {
        if (list->item(row)->checkState() == Qt::Checked)
            ids.append(Core::Snowflake(list->item(row)->data(IdRole).toULongLong()));
    }
    return ids;
}

void PostTagsPopup::updateAvailable()
{
    const bool full = chosen().size() >= MAX_APPLIED_TAGS;
    QSignalBlocker blocker(list);
    for (int row = 0; row < list->count(); row++) {
        QListWidgetItem *item = list->item(row);
        const bool available = (moderator || !item->data(ModeratedRole).toBool()) && (!full || item->checkState() == Qt::Checked);
        item->setFlags(available ? Qt::ItemIsEnabled | Qt::ItemIsUserCheckable : Qt::NoItemFlags);
    }
}

void PostTagsPopup::save()
{
    const QList<Core::Snowflake> ids = chosen();
    const QList<Core::Snowflake> applied = post.appliedTags.valueOr({});
    const bool changed = ids.size() != applied.size() || std::any_of(ids.begin(), ids.end(), [&](Core::Snowflake id) { return !applied.contains(id); });
    if (instance && changed) {
        Discord::ChannelEdit edit;
        edit.appliedTags = ids;
        if (post.isArchived())
            edit.archived = false; // or nothing else of it can be changed
        instance->discord()->modifyChannel(post.id.get(), edit, [parent = QPointer<QWidget>(parentWidget())](const Core::Result<void> &saved) {
            if (!saved.success() && parent)
                GuildSettingsPage::showError(parent, saved.error);
        });
    }
    accept();
}

} // namespace UI
} // namespace Acheron
