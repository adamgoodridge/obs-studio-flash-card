#include "flash-card-dock.hpp"

#include <QComboBox>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include "flash-card-settings.hpp"
#include "card-icon-window.hpp"
#include <QTabWidget>

void FlashCardDock::connectSignals()
{
	connectContentSignals();
	connectCardSignals();
}

void FlashCardDock::connectContentSignals()
{
	connect(previousButton, &QPushButton::clicked,
		this, &FlashCardDock::previousParagraph);
	connect(nextButton, &QPushButton::clicked,
		this, &FlashCardDock::nextParagraph);
	connect(speakButton, &QPushButton::clicked,
		this, &FlashCardDock::speakParagraph);
	connect(stopButton, &QPushButton::clicked,
		this, &FlashCardDock::stopSpeaking);
	connect(settingsButton, &QPushButton::clicked,
		this, &FlashCardDock::openSettings);
	connect(collectionTabs, &QTabWidget::currentChanged,
		this, [this](int index) {
			if (index == 0)
				activateCommonCollection();
			else if (topicCombo->currentIndex() >= 0)
				activateTopicCollection(topicCombo->currentIndex());
		});
	connect(commonImportButton, &QPushButton::clicked,
		this, &FlashCardDock::importCommonCsv);
	connect(commonReloadButton, &QPushButton::clicked,
		this, &FlashCardDock::reloadCsv);
	connect(topicAddButton, &QPushButton::clicked,
		this, &FlashCardDock::addTopicCsv);
	connect(topicRemoveButton, &QPushButton::clicked,
		this, &FlashCardDock::removeTopicCsv);
	connect(topicReloadButton, &QPushButton::clicked,
		this, &FlashCardDock::reloadAllCsv);
	connect(topicCombo, qOverload<int>(&QComboBox::currentIndexChanged),
		this, &FlashCardDock::topicChanged);
	connect(autoplayButton, &QPushButton::toggled,
		this, [this](bool) { toggleAutoplay(); });
	connect(autoplayTimer, &QTimer::timeout,
		this, &FlashCardDock::autoplayNext);
	connect(speechTimer, &QTimer::timeout,
		this, &FlashCardDock::speechStateTick);
}

void FlashCardDock::connectCardSignals()
{
	connect(cardList, &QListWidget::itemClicked,
		this, &FlashCardDock::selectImportedCard);
	connect(cardList, &QListWidget::itemDoubleClicked,
		this, &FlashCardDock::doubleClickImportedCard);
	connect(settingsDialog, &FlashCardSettings::settingsChanged,
		this, &FlashCardDock::updatePreview);
	connect(settingsDialog, &FlashCardSettings::speakOnSelectChanged,
		this, [this](bool enabled) {
			emit speakOnSelectChanged(enabled);
			publishControllerState();
		});
	connect(openIconButton, &QPushButton::clicked,
		this, &FlashCardDock::openIconWindow);
	connect(iconWindow, &CardIconWindow::cardSelected,
		this, &FlashCardDock::iconCardSelected);
	connect(iconWindow, &CardIconWindow::windowOpened,
		this, &FlashCardDock::applyCardView);
	connect(iconWindow, &CardIconWindow::windowClosed,
		this, &FlashCardDock::applyCardView);
}
