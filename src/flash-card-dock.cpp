#include "flash-card-dock.hpp"
#include "card-source.hpp"
#include "text-to-speech.hpp"
#include "flash-card-settings.hpp"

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
	setWindowTitle("Flash Card");
	setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
	createWidgets();
	createLayout();
	connectSignals();
	rebuildParagraphs();
}

void FlashCardDock::previousParagraph()
{
	if (currentParagraph > 0) {
		currentParagraph--;
		showCurrentParagraph();
	}
}

void FlashCardDock::nextParagraph()
{
	int count = csvMode ? cardTexts.size() : paragraphs.size();
	if (currentParagraph + 1 < count) {
		currentParagraph++;
		showCurrentParagraph();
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
		autoplayButton->setText("Autoplay");
	}
}

void FlashCardDock::toggleAutoplay()
{
	if (!csvMode || cardTexts.isEmpty())
		return;
	autoplayRunning = autoplayButton->isChecked();
	autoplayButton->setText(autoplayRunning ? "Stop Autoplay" : "Autoplay");
	if (autoplayRunning) {
		currentParagraph = 0;
		autoplayGapReady = false;
		cardList->setCurrentRow(currentParagraph);
		showCurrentParagraph();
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
		autoplayTimer->setInterval(2000);
		autoplayTimer->start();
		return;
	}
	currentParagraph++;
	if (currentParagraph >= cardTexts.size()) {
		autoplayRunning = false;
		autoplayTimer->stop();
		autoplayButton->setChecked(false);
		autoplayButton->setText("Autoplay");
		return;
	}
	autoplayGapReady = false;
	autoplayTimer->setInterval(100);
	cardList->setCurrentRow(currentParagraph);
	showCurrentParagraph();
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
