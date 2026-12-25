#include "flash-card-dock.hpp"
#include "card-source.hpp"
#include "text-to-speech.hpp"
#include "flash-card-settings.hpp"
#include "preset-colours.hpp"
#include "app-constants.hpp"

#include <QComboBox>
#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QSpinBox>
#include <QTextEdit>
#include <QStringList>
#include <QRegularExpression>

uint32_t colorValue(const QString &name)
{
	if (name.startsWith('#') && name.size() == 7) {
		bool ok;
		uint32_t value = name.mid(1).toUInt(&ok, 16);
		return ok ? AppConstants::OpaqueAlphaMask | value
			  : AppConstants::NavyArgb;
	}
	return presetColour(name);
}

void FlashCardDock::rebuildParagraphs()
{
	paragraphs.clear();
	currentParagraph = 0;
	updateCard();
}

void FlashCardDock::updateCard()
{
	QString text = csvMode && !cardTexts.isEmpty()
			       ? cardTexts[currentParagraph]
			       : QString();
	updateFlashCard(text,
		settingsDialog->cardWidth(), settingsDialog->cardHeight(),
		settingsDialog->fontSize(),
		colorValue(settingsDialog->resolvedTextColor()),
		colorValue(settingsDialog->resolvedBackgroundColor()),
		settingsDialog->borderRadius());
}

void FlashCardDock::speakParagraph()
{
	if (csvMode) {
		if (spokenTexts.isEmpty())
			return;
		speakText(spokenTexts[currentParagraph]);
	}
	if (!paragraphs.isEmpty())
		speakText(paragraphs[currentParagraph]);
}

void FlashCardDock::speakText(const QString &text)
{
	TextToSpeech::stop();
	cardSpeechPlaying = TextToSpeech::speak(
		text, settingsDialog->speechRate(), settingsDialog->voice());
	if (cardSpeechPlaying)
		speechTimer->start();
	else
		speechTimer->stop();
	publishControllerState();
}

void FlashCardDock::speechStateTick()
{
	if (!cardSpeechPlaying || TextToSpeech::isSpeaking())
		return;
	cardSpeechPlaying = false;
	speechTimer->stop();
	publishControllerState();
}
