#include "CreatePollPopup.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace Acheron {
namespace UI {

namespace {
constexpr int QuestionMaxLength = 300;
constexpr int AnswerMaxLength = 55;
constexpr int MaxAnswers = 10;
constexpr int MinAnswers = 1;
constexpr int AnswersAtFirst = 2;
constexpr int DefaultHours = 24;
constexpr int TextWidth = 360;
} // namespace

CreatePollPopup::CreatePollPopup(QWidget *parent)
    : BasePopup(parent)
{
    auto *layout = new QVBoxLayout(getContainer());
    layout->setSpacing(12);
    layout->setContentsMargins(24, 24, 24, 24);

    auto *titleLabel = new QLabel(tr("Create a Poll"), getContainer());
    QFont titleFont = titleLabel->font();
    titleFont.setBold(true);
    titleFont.setPointSize(titleFont.pointSize() + 2);
    titleLabel->setFont(titleFont);
    layout->addWidget(titleLabel);

    questionEdit = new QLineEdit(getContainer());
    questionEdit->setMaxLength(QuestionMaxLength);
    questionEdit->setMinimumWidth(TextWidth);
    questionEdit->setPlaceholderText(tr("What question do you want to ask?"));
    connect(questionEdit, &QLineEdit::textChanged, this, &CreatePollPopup::update);
    layout->addWidget(questionEdit);

    answersLayout = new QVBoxLayout();
    answersLayout->setSpacing(6);
    layout->addLayout(answersLayout);

    addButton = new QPushButton(tr("Add Another Answer"), getContainer());
    addButton->setAutoDefault(false);
    connect(addButton, &QPushButton::clicked, this, [this]() {
        addAnswer();
        answerEdits.last()->setFocus();
    });
    layout->addWidget(addButton, 0, Qt::AlignLeft);

    durationCombo = new QComboBox(getContainer());
    durationCombo->addItem(tr("1 hour"), 1);
    durationCombo->addItem(tr("4 hours"), 4);
    durationCombo->addItem(tr("8 hours"), 8);
    durationCombo->addItem(tr("24 hours"), 24);
    durationCombo->addItem(tr("3 days"), 72);
    durationCombo->addItem(tr("1 week"), 168);
    durationCombo->addItem(tr("2 weeks"), 336);
    durationCombo->setCurrentIndex(durationCombo->findData(DefaultHours));
    auto *form = new QFormLayout();
    form->addRow(tr("Duration"), durationCombo);
    layout->addLayout(form);

    multipleCheck = new QCheckBox(tr("Allow multiple answers"), getContainer());
    layout->addWidget(multipleCheck);

    auto *buttons = new QDialogButtonBox(getContainer());
    createButton = buttons->addButton(tr("Post"), QDialogButtonBox::AcceptRole);
    buttons->addButton(QDialogButtonBox::Cancel);
    createButton->setDefault(true);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    for (int i = 0; i < AnswersAtFirst; i++)
        addAnswer();
    questionEdit->setFocus();
}

void CreatePollPopup::addAnswer()
{
    auto *edit = new QLineEdit(getContainer());
    edit->setMaxLength(AnswerMaxLength);
    edit->setPlaceholderText(tr("Answer %1").arg(answerEdits.size() + 1));
    connect(edit, &QLineEdit::textChanged, this, &CreatePollPopup::update);
    answersLayout->addWidget(edit);
    answerEdits.append(edit);
    update();
}

void CreatePollPopup::update()
{
    const Discord::PollCreate current = poll();
    addButton->setVisible(answerEdits.size() < MaxAnswers);
    createButton->setEnabled(!current.question.isEmpty() && current.answers.size() >= MinAnswers);
}

// without the answers that were left empty
Discord::PollCreate CreatePollPopup::poll() const
{
    Discord::PollCreate poll;
    poll.question = questionEdit->text().trimmed();
    for (const QLineEdit *edit : answerEdits) {
        const QString answer = edit->text().trimmed();
        if (!answer.isEmpty())
            poll.answers.append(answer);
    }
    poll.hours = durationCombo->currentData().toInt();
    poll.allowsMultiple = multipleCheck->isChecked();
    return poll;
}

} // namespace UI
} // namespace Acheron
