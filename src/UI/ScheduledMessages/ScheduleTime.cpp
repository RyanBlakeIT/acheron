#include "ScheduleTime.hpp"

#include <QCoreApplication>
#include <QDateTimeEdit>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLocale>
#include <QMenu>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>

#include "UI/Dialogs/BasePopup.hpp"

namespace Acheron {
namespace UI {
namespace ScheduleTime {

namespace {

// as the official client
constexpr int PRESET_HOURS[] = { 9, 13 };

QString tr(const char *text)
{
    return QCoreApplication::translate("ScheduleTime", text);
}

class TimePopup : public BasePopup
{
public:
    TimePopup(const QDateTime &from, QWidget *parent) : BasePopup(parent)
    {
        setAttribute(Qt::WA_DeleteOnClose);
        auto *layout = new QVBoxLayout(getContainer());
        layout->setSpacing(10);
        layout->setContentsMargins(24, 24, 24, 24);

        auto *title = new QLabel(tr("Schedule Message"), getContainer());
        QFont titleFont = title->font();
        titleFont.setBold(true);
        titleFont.setPointSize(titleFont.pointSize() + 2);
        title->setFont(titleFont);
        layout->addWidget(title);

        edit = new QDateTimeEdit(getContainer());
        edit->setCalendarPopup(true);
        const QLocale locale;
        edit->setDisplayFormat(locale.dateFormat(QLocale::ShortFormat) + QLatin1Char(' ') + locale.timeFormat(QLocale::ShortFormat));
        const QDateTime now = QDateTime::currentDateTime();
        edit->setDateRange(now.date(), now.addSecs(MAX_AHEAD_SECONDS).date());
        edit->setDateTime(from);
        layout->addWidget(edit);

        auto *hint = new QLabel(tr("At least 10 minutes and at most 8 days from now"), getContainer());
        hint->setForegroundRole(QPalette::PlaceholderText);
        layout->addWidget(hint);

        auto *buttons = new QDialogButtonBox(getContainer());
        buttons->addButton(QDialogButtonBox::Cancel);
        QPushButton *confirm = buttons->addButton(tr("Schedule"), QDialogButtonBox::AcceptRole);
        confirm->setDefault(true);
        const auto update = [this, confirm] { confirm->setEnabled(isAllowed(time())); };
        connect(edit, &QDateTimeEdit::dateTimeChanged, confirm, update);
        update();
        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        layout->addWidget(buttons);
    }

    [[nodiscard]] QDateTime time() const
    {
        const QDateTime chosen = edit->dateTime();
        return QDateTime(chosen.date(), QTime(chosen.time().hour(), chosen.time().minute()));
    }

private:
    QDateTimeEdit *edit;
};

} // namespace

QString label(const QDateTime &time)
{
    const QDateTime local = time.toLocalTime();
    const QDate today = QDate::currentDate();
    const QLocale locale;
    const QString clock = locale.toString(local.time(), QLocale::ShortFormat);
    if (local.date() == today)
        return tr("Today at %1").arg(clock);
    if (local.date() == today.addDays(1))
        return tr("Tomorrow at %1").arg(clock);
    return tr("%1 at %2").arg(locale.toString(local.date(), QStringLiteral("dddd, MMMM d")), clock);
}

bool isAllowed(const QDateTime &time)
{
    const qint64 ahead = QDateTime::currentDateTime().secsTo(time);
    return ahead >= MIN_AHEAD_SECONDS && ahead <= MAX_AHEAD_SECONDS;
}

QList<QDateTime> presets(const QDateTime &now)
{
    QList<QDateTime> times;
    const auto add = [&](const QDateTime &time) {
        if (!times.contains(time))
            times.append(time);
    };
    for (int hour : PRESET_HOURS) {
        const QTime clock(hour, 0);
        const QDateTime today(now.date(), clock);
        add(now.secsTo(today) >= MIN_AHEAD_SECONDS ? today : QDateTime(now.date().addDays(1), clock));
    }
    add(QDateTime(now.date().addDays(8 - now.date().dayOfWeek()), QTime(PRESET_HOURS[0], 0))); // next Monday
    std::sort(times.begin(), times.end());
    return times;
}

void addMenuActions(QMenu *menu, QWidget *dialogParent, const Chosen &chosen)
{
    const QDateTime now = QDateTime::currentDateTime();
    for (const QDateTime &time : presets(now))
        QObject::connect(menu->addAction(label(time)), &QAction::triggered, dialogParent, [chosen, time] { chosen(time); });
    QObject::connect(menu->addAction(tr("Custom...")), &QAction::triggered, dialogParent, [dialogParent, chosen] {
        const QDateTime current = QDateTime::currentDateTime();
        QDateTime from(current.date(), QTime(current.time().hour(), 0));
        do {
            from = from.addSecs(60 * 60);
        } while (!isAllowed(from));
        choose(dialogParent, from, chosen);
    });
}

void choose(QWidget *parent, const QDateTime &from, const Chosen &chosen)
{
    auto *popup = new TimePopup(from, parent);
    QObject::connect(popup, &QDialog::accepted, popup, [popup, chosen] { chosen(popup->time()); });
    popup->open();
}

} // namespace ScheduleTime
} // namespace UI
} // namespace Acheron
