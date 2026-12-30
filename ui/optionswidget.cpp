#include "ui/optionswidget.h"
#include "core/settings.h"

OptionsWidget::OptionsWidget(QWidget *parent, Qt::WindowFlags f)
    : QWidget(parent, f)
{
    for (QLabel * label : {&lUp, &lDown, &lRight, &lLeft, &lReload, &lGrenade, &lChest, &lGuns, &lScope, &lLeaderboard, &lSneak, &lEcho, &lPause, &lRoundLocked, &lDifficultyLocked})
        label->setWordWrap(true);       // so a long line never makes the window wider than a fixed size
    qvBoxLayout->addWidget(&lUp);
    qvBoxLayout->addWidget(&lDown);
    qvBoxLayout->addWidget(&lRight);
    qvBoxLayout->addWidget(&lLeft);
    qvBoxLayout->addWidget(&lReload);
    qvBoxLayout->addWidget(&lGrenade);
    qvBoxLayout->addWidget(&lChest);
    qvBoxLayout->addWidget(&lGuns);
    qvBoxLayout->addWidget(&lScope);
    qvBoxLayout->addWidget(&lLeaderboard);
    qvBoxLayout->addWidget(&lSneak);
    qvBoxLayout->addWidget(&lEcho);
    qvBoxLayout->addWidget(&lPause);

    for (int minutes : Settings::ROUND_MINUTES_CHOICES)
        roundLength->addItem(QString("%1 minute%2").arg(minutes).arg(minutes == 1 ? "" : "s"), minutes);
    roundLength->setCurrentIndex(Settings::ROUND_MINUTES_CHOICES.indexOf(Settings::roundMinutes()));
    connect(roundLength, QOverload<int>::of(&QComboBox::currentIndexChanged), roundLength, [this](int index)
    {
        Settings::setRoundMinutes(roundLength->itemData(index).toInt());
    });
    roundLayout->addWidget(&lRoundLength);
    roundLayout->addWidget(roundLength);
    roundLayout->addWidget(&lRoundLocked);
    lRoundLocked.setVisible(false);
    roundLayout->addStretch();
    qvBoxLayout->addLayout(roundLayout);

    difficulty->addItem("Easy", int(Settings::BotDifficulty::Easy));
    difficulty->addItem("Normal", int(Settings::BotDifficulty::Normal));
    difficulty->addItem("Hard", int(Settings::BotDifficulty::Hard));
    difficulty->setCurrentIndex(difficulty->findData(int(Settings::botDifficulty())));
    connect(difficulty, QOverload<int>::of(&QComboBox::currentIndexChanged), difficulty, [this](int index)
    {
        Settings::setBotDifficulty(Settings::BotDifficulty(difficulty->itemData(index).toInt()));
    });
    difficultyLayout->addWidget(&lDifficulty);
    difficultyLayout->addWidget(difficulty);
    difficultyLayout->addWidget(&lDifficultyLocked);
    lDifficultyLocked.setVisible(false);
    difficultyLayout->addStretch();
    qvBoxLayout->addLayout(difficultyLayout);
    windowSizeLayout->addWidget(&lWindowSize);
    windowSizeLayout->addWidget(windowSize);
    windowSizeLayout->addStretch();
    qvBoxLayout->addLayout(windowSizeLayout);
    connect(windowSize, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int index)
    {
        if (index >= 0)
            emit windowSizeChosen(windowSize->itemData(index).toSize());
    });
    qvBoxLayout->addWidget(fullscreen);
    connect(fullscreen, &QCheckBox::toggled, this, &OptionsWidget::fullscreenToggled);

    qvBoxLayout->addWidget(bBack);

    connect(bBack, &QPushButton::clicked, this, &OptionsWidget::backClicked);
}

void OptionsWidget::setRoundLengthLocked(bool locked)
{
    roundLength->setEnabled(!locked);
    lRoundLocked.setVisible(locked);
    difficulty->setEnabled(!locked);
    lDifficultyLocked.setVisible(locked);
}

void OptionsWidget::setFullscreenChecked(bool on)
{
    const bool wasBlocked = fullscreen->blockSignals(true);
    fullscreen->setChecked(on);
    fullscreen->blockSignals(wasBlocked);
}

void OptionsWidget::setWindowSizes(const QVector<QPair<QString, QSize>> &sizes, QSize current)
{
    const bool wasBlocked = windowSize->blockSignals(true);
    windowSize->clear();
    for (const auto & size : sizes)
        windowSize->addItem(size.first, size.second);
    const int index = windowSize->findData(current);
    windowSize->setCurrentIndex(index >= 0 ? index : 0);
    windowSize->blockSignals(wasBlocked);
}
