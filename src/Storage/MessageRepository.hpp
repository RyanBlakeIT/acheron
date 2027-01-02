#pragma once

#include <optional>

#include <QHash>
#include <QList>
#include <QSqlDatabase>
#include <QSqlQuery>

#include "BaseRepository.hpp"
#include "Core/Snowflake.hpp"
#include "Discord/Entities.hpp"
#include "UserRepository.hpp"

namespace Acheron {
namespace Storage {

class MessageRepository : public QObject, public BaseRepository
{
    Q_OBJECT
public:
    MessageRepository(Core::Snowflake accountId);

    void saveMessages(const QList<Discord::Message> &messages);
    void saveMessages(const QList<Discord::Message> &messages, QSqlDatabase &db);
    enum class Deletion {
        Hidden = 1,
        Shown = 2,
    };
    void markMessageDeleted(Core::Snowflake messageId, Deletion deletion = Deletion::Hidden);
    [[nodiscard]] QHash<Core::Snowflake, QList<Core::Snowflake>> getShownDeletedMessages(); // by channel
    void updateMessageContent(const Discord::Message &message);
    void updatePoll(Core::Snowflake messageId, const Discord::Poll &poll);
    void updateReactionsJson(Core::Snowflake messageId, const QString &reactionsJson);
    QString getReactionsJson(Core::Snowflake messageId);
    std::optional<Discord::Message> getMessage(Core::Snowflake messageId);

    QList<Discord::Message> getMessagesInRange(Core::Snowflake channelId, Core::Snowflake fromId, Core::Snowflake toId);

private:
    void loadAttachmentsForMessages(QList<Discord::Message> &messages, QSqlDatabase &db);
    Discord::Message readMessageFromQuery(const QSqlQuery &q);

    Core::Snowflake accountId;
    UserRepository userRepository;
};

} // namespace Storage
} // namespace Acheron
