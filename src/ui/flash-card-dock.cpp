#include "flash-card-dock.hpp"
#include "card-source.hpp"
#include "text-to-speech.hpp"
#include "flash-card-settings.hpp"
#include "card-icon-window.hpp"
#include "app-constants.hpp"
#include "button-text-constants.hpp"

#include <QComboBox>
#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QTextEdit>

uint32_t colorValue(const QString &name);

FlashCardDock::FlashCardDock(QWidget *parent)
	: QDockWidget(parent)
{
	setWindowTitle(AppConstants::DockTitle);
	setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
	createWidgets();
	createLayout();
	connectSignals();
	bool registryOk;
	QString registryError;
	collectionRegistry = loadCollectionRegistry(&registryOk, &registryError);
	for (const TopicCollection &topic : collectionRegistry.topics)
		topicCombo->addItem(topic.name);
	if (collectionRegistry.activeKind == "topic")
		collectionTabs->setCurrentIndex(1);
	reloadAllCsv();
	rebuildParagraphs();
}

void FlashCardDock::previousParagraph()
{
	if (currentParagraph > 0) {
		currentParagraph--;
		collectionRegistry.activeIndex = currentParagraph;
		iconWindow->setSelectedIndex(currentParagraph);
		updateCard();
	}
}

void FlashCardDock::nextParagraph()
{
	int count = csvMode ? cardTexts.size() : paragraphs.size();
	if (currentParagraph + 1 < count) {
		currentParagraph++;
		collectionRegistry.activeIndex = currentParagraph;
		iconWindow->setSelectedIndex(currentParagraph);
		updateCard();
	}
}

void FlashCardDock::updatePreview()
{
	applyCardView();
	updateCard();
}

void FlashCardDock::stopSpeaking()
{
	TextToSpeech::stop();
	if (autoplayRunning) {
		autoplayRunning = false;
		autoplayTimer->stop();
		autoplayButton->setChecked(false);
		autoplayButton->setText(ButtonTextConstants::Autoplay);
	}
}

void FlashCardDock::toggleAutoplay()
{
	if (!csvMode || !activeTopicCollection || cardTexts.isEmpty())
		return;
	autoplayRunning = autoplayButton->isChecked();
	autoplayButton->setText(autoplayRunning
		? ButtonTextConstants::StopAutoplay
		: ButtonTextConstants::Autoplay);
	if (autoplayRunning) {
		autoplayGapReady = false;
		cardList->setCurrentRow(currentParagraph);
		updateCard();
		TextToSpeech::stop();
		TextToSpeech::speak(spokenTexts[currentParagraph],
				    settingsDialog->speechRate(),
				    settingsDialog->voice());
		autoplayTimer->start();
	} else {
		autoplayTimer->stop();
		TextToSpeech::stop();
	}
}

void FlashCardDock::autoplayNext()
{
	if (!autoplayRunning)
		return;
	if (TextToSpeech::isSpeaking())
		return;
	if (!autoplayGapReady) {
		autoplayGapReady = true;
		autoplayTimer->setInterval(
			settingsDialog->autoplayGapMilliseconds());
		autoplayTimer->start();
		return;
	}
	currentParagraph++;
	if (currentParagraph >= cardTexts.size()) {
		autoplayRunning = false;
		autoplayTimer->stop();
		autoplayButton->setChecked(false);
		autoplayButton->setText(ButtonTextConstants::Autoplay);
		return;
	}
	autoplayGapReady = false;
	autoplayTimer->setInterval(AppConstants::AutoplayPollInterval);
	collectionRegistry.activeIndex = currentParagraph;
	cardList->setCurrentRow(currentParagraph);
	updateCard();
	TextToSpeech::stop();
	TextToSpeech::speak(spokenTexts[currentParagraph],
			    settingsDialog->speechRate(),
			    settingsDialog->voice());
}

void FlashCardDock::openSettings()
{
	settingsDialog->show();
	settingsDialog->raise();
	settingsDialog->activateWindow();
}

void FlashCardDock::openIconWindow()
{
	if (!settingsDialog->iconViewEnabled())
		return;
	iconWindow->setCards(cardTexts, spokenTexts);
	iconWindow->setSelectedIndex(currentParagraph);
	iconWindow->open();
}

void FlashCardDock::iconCardSelected(int index)
{
	if (!csvMode || index < 0 || index >= cardTexts.size())
		return;
	currentParagraph = index;
	collectionRegistry.activeIndex = index;
	cardList->setCurrentRow(index);
	iconWindow->setSelectedIndex(index);
	updateCard();
	QString error;
	saveCollectionRegistry(collectionRegistry, &error);
	TextToSpeech::stop();
	TextToSpeech::speak(spokenTexts[index],
			    settingsDialog->speechRate(),
			    settingsDialog->voice());
}
