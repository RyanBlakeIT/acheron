#pragma once

#include <QSqlDatabase>

#include "Core/Snowflake.hpp"

namespace Acheron {
namespace Storage {

// the deleted messages that are still shown, in a file of their own per account, as the cache starts over each time
namespace DeletedMessages {

constexpr const char *DaysKeptKey = "chat/keep_deleted_days";
constexpr int DefaultDaysKept = 30;
constexpr int Forever = 0;

// into the new cache, or removes them all if they aren't to be kept anymore
void restore(QSqlDatabase &cache, Core::Snowflake accountId);
// from the cache, with what's needed to show it
void keep(QSqlDatabase &cache, Core::Snowflake accountId, Core::Snowflake messageId);
void removeAll(Core::Snowflake accountId);

} // namespace DeletedMessages

} // namespace Storage
} // namespace Acheron
