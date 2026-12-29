#pragma once

#include <QPointer>

#include <functional>

#include "Core/Result.hpp"
#include "Discord/Entities.hpp"
#include "UI/Dialogs/BasePopup.hpp"

class QLabel;
class QListWidget;
class QPushButton;

namespace Acheron {
namespace Core {
class ClientInstance;
} // namespace Core
namespace UI {

// the account's messages that are still to be sent
class ScheduledMessagesPopup : public BasePopup
{
    Q_OBJECT
public:
    ScheduledMessagesPopup(Core::ClientInstance *instance, QWidget *parent);

private:
    void load();
    void fill();
    void updateButtons();
    void editText();
    void reschedule();
    [[nodiscard]] const Discord::ScheduledMessage *selected() const;
    [[nodiscard]] QString destinationOf(const Discord::ScheduledMessage &message) const;
    [[nodiscard]] std::function<void(const Core::Result<void> &)> reload();

    QPointer<Core::ClientInstance> instance;
    QList<Discord::ScheduledMessage> messages;

    QLabel *status;
    QListWidget *list;
    QPushButton *sendButton;
    QPushButton *editButton;
    QPushButton *timeButton;
    QPushButton *cancelButton;
};

} // namespace UI
} // namespace Acheron
