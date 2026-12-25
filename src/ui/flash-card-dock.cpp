#include "flash-card-dock.hpp"
#include "card-source.hpp"
#include "text-to-speech.hpp"
#include "flash-card-settings.hpp"
#include "card-icon-window.hpp"
#include "app-constants.hpp"
#include "button-text-constants.hpp"
#include "stream-deck-server.hpp"

#include <QComboBox>
#include <QCheckBox>
#include <QDebug>
#include <QJsonArray>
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
	controllerServer = new StreamDeckServer(this);
	controllerServer->setSnapshotProvider(
		[this]() { return controllerStateSnapshot(); });
	controllerServer->setCommandHandler(
		[this](const ControllerProtocol::Command &command,
		       QString *error) {
			controllerCommandInProgress = true;
			bool applied = applyControllerCommand(command, error);
			controllerCommandInProgress = false;
			return applied;
		});
	if (!controllerServer->start())
		qWarning() << "Unable to start Stream Deck controller:"
			   << controllerServer->errorString();
}

bool FlashCardDock::speakOnSelectEnabled() const
{
	return settingsDialog->speakOnSelectEnabled();
}

void FlashCardDock::setSpeakOnSelectEnabled(bool enabled)
{
	settingsDialog->setSpeakOnSelectEnabled(enabled);
}

void FlashCardDock::selectCard(int index)
{
	int count = csvMode ? cardTexts.size() : paragraphs.size();
	if (index < 0 || index >= count)
		return;
	currentParagraph = index;
	if (csvMode) {
		setActiveCollectionSelectedIndex(&collectionRegistry, index);
		cardList->setCurrentRow(index);
		iconWindow->setSelectedIndex(index);
	}
	updateCard();
	if (csvMode) {
		QString error;
		saveCollectionRegistry(collectionRegistry, &error);
	}
	controllerPage = csvMode ? index / ControllerProtocol::CardsPerPage : 0;
	if (settingsDialog->speakOnSelectEnabled()) {
		speakText(csvMode ? spokenTexts[index] : paragraphs[index]);
	}
	publishControllerState();
}

QJsonObject FlashCardDock::controllerStateSnapshot()
{
	QJsonArray cards;
	for (int i = 0; i < cardTexts.size(); ++i) {
		cards.append(QJsonObject{
			{"id", cardIds.value(i)},
			{"cardText", cardTexts.value(i)},
			{"spokenText", spokenTexts.value(i)},
		});
	}
	int pageCount = cardTexts.isEmpty()
		? 0
		: (cardTexts.size() + ControllerProtocol::CardsPerPage - 1) /
			  ControllerProtocol::CardsPerPage;
	return {
		{"collection", QJsonObject{
			{"kind", csvMode ? collectionRegistry.activeKind : "none"},
			{"name", csvMode && collectionRegistry.activeKind == "topic"
					 ? collectionRegistry.activeTopic
					 : "Common"},
		}},
		{"cards", cards},
		{"selectedCardIndex",
		 csvMode && !cardTexts.isEmpty() ? currentParagraph : -1},
		{"page", controllerPage},
		{"pageCount", pageCount},
		{"cardsPerPage", ControllerProtocol::CardsPerPage},
		{"speakOnSelect", settingsDialog->speakOnSelectEnabled()},
		{"speechActive", cardSpeechPlaying},
	};
}

bool FlashCardDock::applyControllerCommand(
	const ControllerProtocol::Command &command, QString *error)
{
	switch (command.type) {
	case ControllerProtocol::CommandType::SelectCard:
		if (!csvMode || command.index >= cardTexts.size()) {
			*error = "cardIndex is outside the active collection";
			return false;
		}
		selectCard(command.index);
		return true;
	case ControllerProtocol::CommandType::SetPage: {
		int pageCount = cardTexts.isEmpty()
			? 0
			: (cardTexts.size() +
			   ControllerProtocol::CardsPerPage - 1) /
				  ControllerProtocol::CardsPerPage;
		if (!csvMode || command.index >= pageCount) {
			*error = "page is outside the active collection";
			return false;
		}
		controllerPage = command.index;
		return true;
	}
	case ControllerProtocol::CommandType::SetSpeakOnSelect:
		settingsDialog->setSpeakOnSelectEnabled(command.enabled);
		return true;
	case ControllerProtocol::CommandType::PlaySelected:
		if (!csvMode || currentParagraph < 0 ||
		    currentParagraph >= spokenTexts.size()) {
			*error = "no selected Card is available";
			return false;
		}
		if (spokenTexts[currentParagraph].isEmpty()) {
			*error = "the selected Card has no Spoken Text";
			return false;
		}
		speakText(spokenTexts[currentParagraph]);
		return true;
	case ControllerProtocol::CommandType::StopSpeech:
		stopSpeaking();
		return true;
	}
	*error = "unsupported command";
	return false;
}

void FlashCardDock::publishControllerState()
{
	if (controllerServer && !controllerCommandInProgress)
		controllerServer->broadcastSnapshot();
}

void FlashCardDock::previousParagraph()
{
	if (currentParagraph > 0)
		selectCard(currentParagraph - 1);
}

void FlashCardDock::nextParagraph()
{
	int count = csvMode ? cardTexts.size() : paragraphs.size();
	if (currentParagraph + 1 < count)
		selectCard(currentParagraph + 1);
}

void FlashCardDock::updatePreview()
{
	applyCardView();
	updateCard();
	publishControllerState();
}

void FlashCardDock::stopSpeaking()
{
	TextToSpeech::stop();
	if (cardSpeechPlaying) {
		cardSpeechPlaying = false;
		speechTimer->stop();
		publishControllerState();
	}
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
		speakText(spokenTexts[currentParagraph]);
		autoplayTimer->start();
	} else {
		stopSpeaking();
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
	setActiveCollectionSelectedIndex(&collectionRegistry, currentParagraph);
	controllerPage = currentParagraph /
		ControllerProtocol::CardsPerPage;
	cardList->setCurrentRow(currentParagraph);
	updateCard();
	QString error;
	saveCollectionRegistry(collectionRegistry, &error);
	speakText(spokenTexts[currentParagraph]);
	publishControllerState();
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
	selectCard(index);
}
