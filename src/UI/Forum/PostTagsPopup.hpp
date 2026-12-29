#pragma once

#include <QPointer>

#include "Discord/Entities.hpp"
#include "UI/Dialogs/BasePopup.hpp"

class QListWidget;
class QMenu;

namespace Acheron {
namespace Core {
class ClientInstance;
} // namespace Core
namespace UI {

// the tags of a post in a forum
class PostTagsPopup : public BasePopup
{
    Q_OBJECT
public:
    PostTagsPopup(Core::ClientInstance *instance, const Discord::Channel &post, QWidget *parent);

    // only if the account may change them, its own posts or as a moderator
    static void addMenuAction(QMenu *menu, QWidget *dialogParent, Core::ClientInstance *instance, Core::Snowflake threadId);

private:
    void updateAvailable();
    void save();
    [[nodiscard]] QList<Core::Snowflake> chosen() const;
    [[nodiscard]] static bool isModerator(Core::ClientInstance *instance, const Discord::Channel &post);

    static constexpr int MAX_APPLIED_TAGS = 5;

    QPointer<Core::ClientInstance> instance;
    Discord::Channel post;
    bool moderator;
    QListWidget *list;
};

} // namespace UI
} // namespace Acheron
