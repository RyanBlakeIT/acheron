#include "ScheduledMessagesPopup.hpp"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>

#include "Core/ClientInstance.hpp"
#include "UI/GuildSettings/GuildSettingsPage.hpp"

#include "ScheduleTime.hpp"

namespace Acheron {
namespace UI {

using Discord::ScheduledMessage;

namespace {

constexpr int PreviewLength = 120;

void addTitle(QVBoxLayout *layout, const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    QFont font = label->font();
    font.setBold(true);
    font.setPointSize(font.pointSize() + 2);
    label->setFont(font);
    layout->addWidget(label);
}

class EditTextPopup : public BasePopup
{
public:
    EditTextPopup(const QString &text, QWidget *parent) : BasePopup(parent)
    {
        setAttribute(Qt::WA_DeleteOnClose);
        auto *layout = new QVBoxLayout(getContainer());
        layout->setSpacing(10);
        layout->setContentsMargins(24, 24, 24, 24);
        addTitle(layout, tr("Edit Message"), getContainer());

        edit = new QPlainTextEdit(text, getContainer());
        edit->setMinimumSize(420, 140);
        layout->addWidget(edit);

        auto *buttons = new QDialogButtonBox(getContainer());
        buttons->addButton(QDialogButtonBox::Cancel);
        buttons->addButton(tr("Save"), QDialogButtonBox::AcceptRole);
        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        layout->addWidget(buttons);
        edit->setFocus();
    }

    [[nodiscard]] QString text() const { return edit->toPlainText().trimmed(); }

private:
    QPlainTextEdit *edit;
};

} // namespace

ScheduledMessagesPopup::ScheduledMessagesPopup(Core::ClientInstance *instance, QWidget *parent) : BasePopup(parent), instance(instance)
{
    setAttribute(Qt::WA_DeleteOnClose);

    auto *layout = new QVBoxLayout(getContainer());
    layout->setSpacing(10);
    layout->setContentsMargins(24, 24, 24, 24);
    addTitle(layout, tr("Scheduled Messages"), getContainer());

    status = new QLabel(getContainer());
    status->setTextFormat(Qt::PlainText);
    status->setWordWrap(true);
    layout->addWidget(status);

    list = new QListWidget(getContainer());
    list->setMinimumSize(520, 260);
    list->setWordWrap(true);
    list->setAlternatingRowColors(true);
    layout->addWidget(list, 1);

    auto *actions = new QHBoxLayout();
    const auto addButton = [&](const QString &text) {
        auto *button = new QPushButton(text, getContainer());
        button->setAutoDefault(false);
        actions->addWidget(button);
        return button;
    };
    sendButton = addButton(tr("Send Now"));
    editButton = addButton(tr("Edit Message"));
    timeButton = addButton(tr("Change Time"));
    cancelButton = addButton(tr("Delete"));
    actions->addStretch(1);
    QPushButton *close = addButton(tr("Close"));
    layout->addLayout(actions);

    connect(list, &QListWidget::currentItemChanged, this, &ScheduledMessagesPopup::updateButtons);
    connect(sendButton, &QPushButton::clicked, this, [this] {
        if (const ScheduledMessage *message = selected())
            this->instance->discord()->sendScheduledMessageNow(message->id.get(), reload());
    });
    connect(cancelButton, &QPushButton::clicked, this, [this] {
        if (const ScheduledMessage *message = selected())
            this->instance->discord()->deleteScheduledMessage(message->id.get(), reload());
    });
    connect(editButton, &QPushButton::clicked, this, &ScheduledMessagesPopup::editText);
    connect(timeButton, &QPushButton::clicked, this, &ScheduledMessagesPopup::reschedule);
    connect(close, &QPushButton::clicked, this, &QDialog::reject);

    load();
}

const ScheduledMessage *ScheduledMessagesPopup::selected() const
{
    const int row = list->currentRow();
    return instance && row >= 0 && row < messages.size() ? &messages[row] : nullptr;
}

std::function<void(const Core::Result<void> &)> ScheduledMessagesPopup::reload()
{
    return [self = QPointer<ScheduledMessagesPopup>(this)](const Core::Result<void> &result) {
        if (!self)
            return;
        if (!result.success())
            GuildSettingsPage::showError(self, result.error);
        self->load();
    };
}

void ScheduledMessagesPopup::load()
{
    if (!instance)
        return;
    if (messages.isEmpty())
        status->setText(tr("Loading..."));
    updateButtons();
    instance->discord()->fetchScheduledMessages([self = QPointer<ScheduledMessagesPopup>(this)](const Core::Result<QList<ScheduledMessage>> &result) {
        if (!self)
            return;
        if (!result.success()) {
            self->status->setText(tr("Couldn't load them: %1").arg(result.error));
            return;
        }
        self->messages = *result.value;
        std::sort(self->messages.begin(), self->messages.end(), [](const ScheduledMessage &a, const ScheduledMessage &b) { return a.sendAt.get() < b.sendAt.get(); });
        self->fill();
    });
}

QString ScheduledMessagesPopup::destinationOf(const ScheduledMessage &message) const
{
    const auto channel = instance ? instance->getChannel(message.channelId.get()) : std::nullopt;
    if (!channel)
        return tr("Unknown channel");
    if (!channel->guildId.hasValue() || !channel->guildId->isValid())
        return instance->users()->getPrivateChannelName(*channel);
    const auto guild = instance->getGuild(channel->guildId.get());
    const QString name = QLatin1Char('#') + channel->name.valueOr(QString());
    return guild ? tr("%1 in %2").arg(name, guild->name.get()) : name;
}

void ScheduledMessagesPopup::fill()
{
    const int row = list->currentRow();
    list->clear();
    for (const ScheduledMessage &message : std::as_const(messages)) {
        QString text = message.content.simplified();
        if (text.size() > PreviewLength)
            text = text.left(PreviewLength - 1) + QChar(0x2026);
        if (message.attachmentCount > 0)
            text += (text.isEmpty() ? QString() : QStringLiteral(" ")) + tr("(with files)");
        if (message.isPoll)
            text = tr("(a poll)");
        const QString when = message.failed() ? tr("Couldn't be sent") : ScheduleTime::label(message.sendAt.get());
        list->addItem(QStringLiteral("%1 \u2013 %2\n%3").arg(when, destinationOf(message), text));
    }
    list->setCurrentRow(qBound(0, row, int(messages.size()) - 1));
    status->setText(messages.isEmpty() ? tr("Nothing is scheduled.") : tr("Discord sends these at their time, even when Acheron isn't running."));
    updateButtons();
}

void ScheduledMessagesPopup::updateButtons()
{
    const ScheduledMessage *message = selected();
    const bool reachable = message && instance->getChannel(message->channelId.get());
    sendButton->setEnabled(reachable);
    editButton->setEnabled(reachable && !message->isPoll);
    timeButton->setEnabled(reachable);
    cancelButton->setEnabled(message);
}

void ScheduledMessagesPopup::editText()
{
    const ScheduledMessage *message = selected();
    if (!message)
        return;
    auto *popup = new EditTextPopup(message->content, this);
    connect(popup, &QDialog::accepted, this, [this, popup, edited = *message] {
        const QString text = popup->text();
        if (instance && text != edited.content && (!text.isEmpty() || edited.attachmentCount > 0))
            instance->discord()->editScheduledMessage(edited.id.get(), text, edited.flags, reload());
    });
    popup->open();
}

void ScheduledMessagesPopup::reschedule()
{
    const ScheduledMessage *message = selected();
    if (!message)
        return;
    ScheduleTime::choose(this, message->sendAt->toLocalTime(), [this, id = message->id.get()](const QDateTime &time) {
        if (instance)
            instance->discord()->rescheduleMessage(id, time, reload());
    });
}

} // namespace UI
} // namespace Acheron
