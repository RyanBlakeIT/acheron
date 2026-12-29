#pragma once

#include <QCoreApplication>
#include <QList>
#include <QString>

#include <functional>

#include "Core/Snowflake.hpp"

class QMenu;
class QWidget;

namespace Acheron {
namespace Core {
class ClientInstance;
} // namespace Core

namespace UI {

class FriendActions
{
    Q_DECLARE_TR_FUNCTIONS(FriendActions)

public:
    struct Action
    {
        QString label;
        std::function<void()> run;
    };

    // to add or accept them, cancel the request or remove them. location is where in the client it's chosen,
    // as the official client names it
    [[nodiscard]] static QList<Action> forUser(QWidget *parent, Core::ClientInstance *instance, Core::Snowflake userId, const QString &location);
    // failed isn't called for a stranger that the user then doesn't want to accept
    static void add(QWidget *parent, Core::ClientInstance *instance, Core::Snowflake userId, const QString &location, const std::function<void(const QString &error)> &failed, bool confirmedStranger = false);
    static void addUserActions(QMenu *menu, QWidget *parent, Core::ClientInstance *instance, Core::Snowflake userId);
};

} // namespace UI
} // namespace Acheron
