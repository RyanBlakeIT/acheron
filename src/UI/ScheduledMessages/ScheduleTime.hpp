#pragma once

#include <QDateTime>

#include <functional>

class QMenu;
class QWidget;

namespace Acheron {
namespace UI {

// when a message can be scheduled for
namespace ScheduleTime {

constexpr int MIN_AHEAD_SECONDS = 10 * 60;
constexpr int MAX_AHEAD_SECONDS = 8 * 24 * 60 * 60;

using Chosen = std::function<void(const QDateTime &)>;

[[nodiscard]] QString label(const QDateTime &time);
[[nodiscard]] QList<QDateTime> presets(const QDateTime &now);
[[nodiscard]] bool isAllowed(const QDateTime &time);

void addMenuActions(QMenu *menu, QWidget *dialogParent, const Chosen &chosen);
void choose(QWidget *parent, const QDateTime &from, const Chosen &chosen);

} // namespace ScheduleTime
} // namespace UI
} // namespace Acheron
