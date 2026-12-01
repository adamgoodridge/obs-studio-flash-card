#include "flash-card-dock.hpp"

#include <QComboBox>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include "flash-card-settings.hpp"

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
	connect(importCsvButton, &QPushButton::clicked,
		this, &FlashCardDock::importCsv);
	connect(reloadCsvButton, &QPushButton::clicked,
		this, &FlashCardDock::reloadCsv);
	connect(settingsButton, &QPushButton::clicked,
		this, &FlashCardDock::openSettings);
	connect(autoplayButton, &QPushButton::toggled,
		this, [this](bool) { toggleAutoplay(); });
	connect(autoplayTimer, &QTimer::timeout,
		this, &FlashCardDock::autoplayNext);
}

void FlashCardDock::connectCardSignals()
{
	connect(cardList, &QListWidget::itemClicked,
		this, &FlashCardDock::selectImportedCard);
	connect(cardList, &QListWidget::itemDoubleClicked,
		this, &FlashCardDock::doubleClickImportedCard);
	connect(settingsDialog, &FlashCardSettings::settingsChanged,
		this, &FlashCardDock::updatePreview);
}
