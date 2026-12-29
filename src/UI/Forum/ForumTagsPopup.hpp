#pragma once

#include <QPointer>

#include "Discord/Entities.hpp"
#include "UI/Dialogs/BasePopup.hpp"

class QCheckBox;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPushButton;

namespace Acheron {
namespace Core {
class ClientInstance;
} // namespace Core
namespace UI {

// the tags that posts in a forum can have
class ForumTagsPopup : public BasePopup
{
    Q_OBJECT
public:
    ForumTagsPopup(Core::ClientInstance *instance, const Discord::Channel &forum, QWidget *parent);

private:
    void addItem(const Discord::ForumTag &tag);
    void showTag(const QListWidgetItem *item);
    void updateButtons();
    void save();

    [[nodiscard]] static QString labelOf(const Discord::ForumTag &tag);

    static constexpr int MAX_TAGS = 20;
    static constexpr int MAX_NAME_LENGTH = 20;

    QPointer<Core::ClientInstance> instance;
    Discord::Channel forum;

    QListWidget *list;
    QLineEdit *nameEdit;
    QLineEdit *emojiEdit;
    QCheckBox *moderatedCheck;
    QCheckBox *requiredCheck;
    QPushButton *addButton;
    QPushButton *removeButton;
    QPushButton *saveButton;
};

} // namespace UI
} // namespace Acheron
