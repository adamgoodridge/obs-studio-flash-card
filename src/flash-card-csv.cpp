#include "flash-card-dock.hpp"
#include "csv-cards.hpp"
#include "text-to-speech.hpp"
#include "flash-card-settings.hpp"

#include <QFileDialog>
#include <QListWidget>
#include <QLineEdit>
#include <QSpinBox>
#include <QPushButton>
#include <QIcon>
#include <QPixmap>
#include <QPainter>
#include <QRect>
#include <QColor>
#include <QFont>

namespace {
QIcon createCardIcon(const QString &card, const QString &spoken)
{
	QPixmap pixmap(180, 100);
	pixmap.fill(QColor("#111827"));
	QPainter painter(&pixmap);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setPen(QColor("#FFFFFF"));
	painter.setFont(QFont("Arial", 12, QFont::Bold));
	painter.drawText(QRect(10, 8, 160, 48),
			 Qt::AlignCenter | Qt::TextWordWrap,
			 card);
	painter.setFont(QFont("Arial", 8));
	painter.setPen(QColor("#60A5FA"));
	painter.drawText(QRect(10, 64, 160, 28),
			 Qt::AlignCenter | Qt::TextWordWrap,
			 spoken);
	return QIcon(pixmap);
}
}

void FlashCardDock::importCsv()
{
	QString fileName = QFileDialog::getOpenFileName(
		this, "Import Flash Cards", {}, "CSV files (*.csv);;All files (*)");
	if (fileName.isEmpty())
		return;

	csvFilePath = fileName;
	reloadCsv();
	reloadCsvButton->setEnabled(true);
	autoplayButton->setEnabled(!cardTexts.isEmpty());
}

void FlashCardDock::reloadCsv()
{
	if (csvFilePath.isEmpty())
		return;

	CsvCards cards = readCsvCards(csvFilePath);
	cardTexts = cards.cardTexts;
	spokenTexts = cards.spokenTexts;
	cardList->clear();
	csvMode = true;
	currentParagraph = 0;
	for (int i = 0; i < cardTexts.size(); ++i) {
		QString card = cardTexts[i].isEmpty() ? "(No card text)" : cardTexts[i];
		QString spoken = spokenTexts[i].isEmpty()
					  ? "(No spoken text)"
					  : spokenTexts[i];
		cardList->addItem(card + "  —  " + spoken);
	}
	if (!cardTexts.isEmpty())
		cardList->setCurrentRow(0);
	applyCardView();
	showCurrentParagraph();
}

void FlashCardDock::applyCardView()
{
	if (settingsDialog->iconViewEnabled()) {
		cardList->setViewMode(QListView::IconMode);
		cardList->setResizeMode(QListView::Adjust);
		cardList->setIconSize(QSize(180, 100));
		cardList->setGridSize(QSize(200, 120));
	} else {
		cardList->setViewMode(QListView::ListMode);
		cardList->setIconSize(QSize(0, 0));
		cardList->setGridSize(QSize());
	}

	for (int i = 0; i < cardTexts.size(); ++i) {
		QListWidgetItem *item = cardList->item(i);
		if (!item)
			continue;
		QString card = cardTexts[i].isEmpty() ? "(No card text)" : cardTexts[i];
		QString spoken = spokenTexts[i].isEmpty()
					  ? "(No spoken text)"
					  : spokenTexts[i];
		item->setText(card + "  —  " + spoken);
		item->setToolTip("Card: " + card + "\nSpeak: " + spoken);
		if (settingsDialog->iconViewEnabled())
			item->setIcon(createCardIcon(card, spoken));
		else
			item->setIcon(QIcon());
	}
}

void FlashCardDock::selectImportedCard(QListWidgetItem *item)
{
	if (!csvMode)
		return;
	int row = cardList->row(item);
	if (row < 0 || row >= cardTexts.size())
		return;
	currentParagraph = row;
	showCurrentParagraph();
	TextToSpeech::stop();
	TextToSpeech::speak(spokenTexts[row], settingsDialog->speechRate(),
			    settingsDialog->voice());
}

void FlashCardDock::doubleClickImportedCard(QListWidgetItem *item)
{
	selectImportedCard(item);
}
