#pragma once

#include <QList>

#include "BasePopup.hpp"
#include "Discord/Entities.hpp"

class QCheckBox;
class QComboBox;
class QLineEdit;
class QPushButton;
class QVBoxLayout;

namespace Acheron {
namespace UI {

class CreatePollPopup : public BasePopup
{
    Q_OBJECT
public:
    explicit CreatePollPopup(QWidget *parent = nullptr);

    [[nodiscard]] Discord::PollCreate poll() const;

private:
    void addAnswer();
    void update();

    QLineEdit *questionEdit;
    QVBoxLayout *answersLayout;
    QList<QLineEdit *> answerEdits;
    QPushButton *addButton;
    QComboBox *durationCombo;
    QCheckBox *multipleCheck;
    QPushButton *createButton;
};

} // namespace UI
} // namespace Acheron
