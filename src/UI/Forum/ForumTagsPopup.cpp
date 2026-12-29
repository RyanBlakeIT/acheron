#include "ForumTagsPopup.hpp"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include "Core/ClientInstance.hpp"
#include "UI/GuildSettings/GuildSettingsPage.hpp"

Q_DECLARE_METATYPE(Acheron::Discord::ForumTag)

namespace Acheron {
namespace UI {

using Discord::ForumTag;

namespace {

constexpr int TagRole = Qt::UserRole;

ForumTag tagOf(const QListWidgetItem *item)
{
    return item->data(TagRole).value<ForumTag>();
}

} // namespace

ForumTagsPopup::ForumTagsPopup(Core::ClientInstance *instance, const Discord::Channel &forum, QWidget *parent)
    : BasePopup(parent), instance(instance), forum(forum)
{
    setAttribute(Qt::WA_DeleteOnClose);

    auto *layout = new QVBoxLayout(getContainer());
    layout->setSpacing(10);
    layout->setContentsMargins(24, 24, 24, 24);

    auto *title = new QLabel(tr("Tags of %1").arg(forum.name.get()), getContainer());
    title->setTextFormat(Qt::PlainText);
    QFont titleFont = title->font();
    titleFont.setBold(true);
    titleFont.setPointSize(titleFont.pointSize() + 2);
    title->setFont(titleFont);
    layout->addWidget(title);

    list = new QListWidget(getContainer());
    list->setDragDropMode(QAbstractItemView::InternalMove);
    list->setMinimumSize(360, 200);
    list->setToolTip(tr("Drag a tag to move it"));
    layout->addWidget(list, 1);

    auto *listButtons = new QHBoxLayout();
    addButton = new QPushButton(tr("Add Tag"), getContainer());
    addButton->setAutoDefault(false);
    removeButton = new QPushButton(tr("Remove"), getContainer());
    removeButton->setAutoDefault(false);
    listButtons->addWidget(addButton);
    listButtons->addWidget(removeButton);
    listButtons->addStretch(1);
    layout->addLayout(listButtons);

    auto *form = new QFormLayout();
    nameEdit = new QLineEdit(getContainer());
    nameEdit->setMaxLength(MAX_NAME_LENGTH);
    form->addRow(tr("Name"), nameEdit);
    emojiEdit = new QLineEdit(getContainer());
    emojiEdit->setPlaceholderText(tr("Optional"));
#ifdef Q_OS_WIN
    emojiEdit->setToolTip(tr("Press the Windows key and the period for a list of emoji"));
#endif
    form->addRow(tr("Emoji"), emojiEdit);
    moderatedCheck = new QCheckBox(tr("Only moderators can apply this tag"), getContainer());
    form->addRow(QString(), moderatedCheck);
    layout->addLayout(form);

    requiredCheck = new QCheckBox(tr("Require a tag on new posts"), getContainer());
    requiredCheck->setChecked(forum.flags.hasValue() && forum.flags->testFlag(Discord::ChannelFlag::REQUIRE_TAG));
    layout->addWidget(requiredCheck);

    auto *buttons = new QDialogButtonBox(getContainer());
    buttons->addButton(QDialogButtonBox::Cancel);
    saveButton = buttons->addButton(tr("Save"), QDialogButtonBox::AcceptRole);
    saveButton->setDefault(true);
    layout->addWidget(buttons);

    for (const ForumTag &tag : forum.availableTags.valueOr({}))
        addItem(tag);

    connect(list, &QListWidget::currentItemChanged, this, &ForumTagsPopup::showTag);
    connect(addButton, &QPushButton::clicked, this, [this] {
        ForumTag tag;
        tag.name = QString();
        tag.moderated = false;
        addItem(tag);
        list->setCurrentRow(list->count() - 1);
        nameEdit->setFocus();
        updateButtons();
    });
    connect(removeButton, &QPushButton::clicked, this, [this] {
        delete list->takeItem(list->currentRow());
        updateButtons();
    });

    const auto change = [this](const std::function<void(ForumTag &)> &apply) {
        QListWidgetItem *item = list->currentItem();
        if (!item)
            return;
        ForumTag tag = tagOf(item);
        apply(tag);
        item->setData(TagRole, QVariant::fromValue(tag));
        item->setText(labelOf(tag));
        updateButtons();
    };
    connect(nameEdit, &QLineEdit::textEdited, this, [change](const QString &text) { change([&](ForumTag &tag) { tag.name = text.trimmed(); }); });
    connect(emojiEdit, &QLineEdit::textEdited, this, [change](const QString &text) {
        change([&](ForumTag &tag) {
            tag.emojiId = nullptr;
            if (text.trimmed().isEmpty())
                tag.emojiName = nullptr;
            else
                tag.emojiName = text.trimmed();
        });
    });
    connect(moderatedCheck, &QCheckBox::clicked, this, [change](bool checked) { change([&](ForumTag &tag) { tag.moderated = checked; }); });
    connect(buttons, &QDialogButtonBox::accepted, this, &ForumTagsPopup::save);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    list->setCurrentRow(0);
    showTag(list->currentItem());
}

QString ForumTagsPopup::labelOf(const ForumTag &tag)
{
    const QString name = tag.name->isEmpty() ? tr("(no name)") : tag.name.get();
    const bool ownEmoji = !tag.emojiId.hasValue() && tag.emojiName.hasValue();
    return ownEmoji ? QStringLiteral("%1 %2").arg(tag.emojiName.get(), name) : name;
}

void ForumTagsPopup::addItem(const ForumTag &tag)
{
    auto *item = new QListWidgetItem(labelOf(tag), list);
    item->setFlags(item->flags() & ~Qt::ItemIsDropEnabled); // only between them
    item->setData(TagRole, QVariant::fromValue(tag));
}

void ForumTagsPopup::showTag(const QListWidgetItem *item)
{
    const ForumTag tag = item ? tagOf(item) : ForumTag();
    nameEdit->setText(item ? tag.name.get() : QString());
    emojiEdit->setText(item && !tag.emojiId.hasValue() && tag.emojiName.hasValue() ? tag.emojiName.get() : QString());
    emojiEdit->setPlaceholderText(item && tag.emojiId.hasValue() ? tr("One of a server's emoji") : tr("Optional"));
    moderatedCheck->setChecked(item && tag.moderated.valueOr(false));
    for (QWidget *field : { static_cast<QWidget *>(nameEdit), static_cast<QWidget *>(emojiEdit), static_cast<QWidget *>(moderatedCheck) })
        field->setEnabled(item);
    updateButtons();
}

void ForumTagsPopup::updateButtons()
{
    bool allNamed = true;
    for (int row = 0; row < list->count(); row++)
        allNamed &= !tagOf(list->item(row)).name->isEmpty();
    addButton->setEnabled(list->count() < MAX_TAGS);
    removeButton->setEnabled(list->currentItem());
    saveButton->setEnabled(allNamed);
}

void ForumTagsPopup::save()
{
    QList<ForumTag> tags;
    for (int row = 0; row < list->count(); row++)
        tags.append(tagOf(list->item(row)));

    const auto same = [](const QList<ForumTag> &a, const QList<ForumTag> &b) {
        return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](const ForumTag &x, const ForumTag &y) { return x.toJson().toBytes() == y.toJson().toBytes(); });
    };
    Discord::ChannelEdit edit;
    if (!same(tags, forum.availableTags.valueOr({})))
        edit.availableTags = tags;
    const Discord::ChannelFlags flags = forum.flags.valueOr({});
    if (flags.testFlag(Discord::ChannelFlag::REQUIRE_TAG) != requiredCheck->isChecked())
        edit.flags = flags ^ Discord::ChannelFlag::REQUIRE_TAG;

    if (instance && !edit.isEmpty()) {
        instance->discord()->modifyChannel(forum.id.get(), edit, [parent = QPointer<QWidget>(parentWidget())](const Core::Result<void> &saved) {
            if (!saved.success() && parent)
                GuildSettingsPage::showError(parent, saved.error);
        });
    }
    accept();
}

} // namespace UI
} // namespace Acheron
