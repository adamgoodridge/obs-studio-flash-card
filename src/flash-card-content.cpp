#include "flash-card-dock.hpp"
#include "card-source.hpp"
#include "text-to-speech.hpp"
#include "flash-card-settings.hpp"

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
	if (name == "Amber") return 0xFFF59E0B;
	if (name == "Red") return 0xFFF87171;
	if (name == "Green") return 0xFF34D399;
	if (name == "Blue") return 0xFF60A5FA;
	if (name == "White") return 0xFFFFFFFF;
	if (name == "Black") return 0xFF000000;
	return 0xFF111827;
}

void FlashCardDock::rebuildParagraphs()
{
	paragraphs.clear();
	currentParagraph = 0;
	showCurrentParagraph();
}

void FlashCardDock::showCurrentParagraph()
{
	if (csvMode) {
		updateCard();
		return;
	}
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
		colorValue(settingsDialog->textColor()),
		colorValue(settingsDialog->backgroundColor()),
		settingsDialog->borderRadius());
}

void FlashCardDock::speakParagraph()
{
	if (csvMode) {
		if (!spokenTexts.isEmpty())
			speakText(spokenTexts[currentParagraph]);
		return;
	}
	if (!paragraphs.isEmpty())
		speakText(paragraphs[currentParagraph]);
}

void FlashCardDock::speakText(const QString &text)
{
	TextToSpeech::stop();
	TextToSpeech::speak(text, settingsDialog->speechRate(),
			    settingsDialog->voice());
}
