#include "flash-card-dock.hpp"
#include "csv-cards.hpp"
#include "text-to-speech.hpp"
#include "flash-card-settings.hpp"
#include "app-constants.hpp"
#include "card-icon-window.hpp"
#include "app-constants.hpp"

#include <QFileDialog>
#include <QListWidget>
#include <QLineEdit>
#include <QSpinBox>
#include <QPushButton>
#include <QComboBox>
#include <QIcon>
#include <QPixmap>
#include <QPainter>
#include <QRect>
#include <QColor>
#include <QFont>
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>

namespace {
QIcon createCardIcon(const QString &card, const QString &spoken)
{
	QPixmap pixmap(AppConstants::IconWidth, AppConstants::IconHeight);
	pixmap.fill(QColor(AppConstants::DefaultBackgroundHex));
	QPainter painter(&pixmap);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setPen(QColor(AppConstants::IconTextHex));
	painter.setFont(QFont("Arial", 12, QFont::Bold));
	painter.drawText(QRect(10, 8, 160, 48),
			 Qt::AlignCenter | Qt::TextWordWrap,
			 card);
	painter.setFont(QFont("Arial", 8));
	painter.setPen(QColor(AppConstants::IconAccentHex));
	painter.drawText(QRect(10, 64, 160, 28),
			 Qt::AlignCenter | Qt::TextWordWrap,
			 spoken);
	return QIcon(pixmap);
}

CsvCards currentCards(const QStringList &ids, const QStringList &texts,
		      const QStringList &spoken)
{
	return {ids, texts, spoken};
}

bool loadCards(const QString &fileName, CsvCards *cards, QWidget *parent)
{
	QString error;
	if (readCsvCards(fileName, cards, &error))
		return true;
	QMessageBox::warning(parent, "Import Flash Cards", error);
	return false;
}
}

void FlashCardDock::importCsv()
{
	importCommonCsv();
}

void FlashCardDock::importCommonCsv()
{
	QString fileName = QFileDialog::getOpenFileName(
		this, "Import Flash Cards", {}, "CSV files (*.csv);;All files (*)");
	if (fileName.isEmpty())
		return;
	CsvCards cards;
	if (!loadCards(fileName, &cards, this))
		return;
	CsvCards previous = currentCards(
		collectionRegistry.commonCardIds,
		collectionRegistry.commonCardTexts,
		collectionRegistry.commonSpokenTexts);
	collectionRegistry.commonPath = fileName;
	collectionRegistry.commonCardIds = cards.cardIds;
	collectionRegistry.commonCardTexts = cards.cardTexts;
	collectionRegistry.commonSpokenTexts = cards.spokenTexts;
	collectionRegistry.activeKind = "common";
	collectionRegistry.commonSelectedIndex = restoredCardIndex(
		previous, collectionRegistry.commonSelectedIndex, cards);
	collectionRegistry.activeIndex =
		collectionRegistry.commonSelectedIndex;
	QString error;
	saveCollectionRegistry(collectionRegistry, &error);
	activateCommonCollection();
}

void FlashCardDock::reloadCsv()
{
	if (collectionRegistry.commonPath.isEmpty())
		return;
	QFile file(collectionRegistry.commonPath);
	if (file.exists()) {
		CsvCards previous = currentCards(
			collectionRegistry.commonCardIds,
			collectionRegistry.commonCardTexts,
			collectionRegistry.commonSpokenTexts);
		CsvCards cards;
		if (!loadCards(collectionRegistry.commonPath, &cards, this))
			return;
		collectionRegistry.commonSelectedIndex = restoredCardIndex(
			previous, collectionRegistry.commonSelectedIndex, cards);
		collectionRegistry.activeIndex =
			collectionRegistry.commonSelectedIndex;
		collectionRegistry.commonCardIds = cards.cardIds;
		collectionRegistry.commonCardTexts = cards.cardTexts;
		collectionRegistry.commonSpokenTexts = cards.spokenTexts;
	}
	cardIds = collectionRegistry.commonCardIds;
	cardTexts = collectionRegistry.commonCardTexts;
	spokenTexts = collectionRegistry.commonSpokenTexts;
	cardList->clear();
	csvMode = true;
	currentParagraph = collectionRegistry.commonSelectedIndex;
	for (int i = 0; i < cardTexts.size(); ++i) {
		QString card = cardTexts[i].isEmpty() ? "(No card text)" : cardTexts[i];
		QString spoken = spokenTexts[i].isEmpty()
					  ? "(No spoken text)"
					  : spokenTexts[i];
		cardList->addItem(card + "  —  " + spoken);
	}
	cardList->setCurrentRow(currentParagraph);
	applyCardView();
	updateCard();
	QString error;
	saveCollectionRegistry(collectionRegistry, &error);
	controllerPage = currentParagraph /
		ControllerProtocol::CardsPerPage;
	publishControllerState();
}

void FlashCardDock::activateCommonCollection()
{
	stopSpeaking();
	activeTopicCollection = false;
	collectionRegistry.activeKind = "common";
	collectionTabs->setCurrentIndex(0);
	cardIds = collectionRegistry.commonCardIds;
	cardTexts = collectionRegistry.commonCardTexts;
	spokenTexts = collectionRegistry.commonSpokenTexts;
	currentParagraph =
		qBound(0, collectionRegistry.commonSelectedIndex,
		       qMax(0, cardTexts.size() - 1));
	if (cardTexts.isEmpty())
		currentParagraph = 0;
	setActiveCollectionSelectedIndex(&collectionRegistry, currentParagraph);
	cardList->clear();
	for (int i = 0; i < cardTexts.size(); ++i) {
		QString card = cardTexts[i].isEmpty() ? "(No card text)" : cardTexts[i];
		QString spoken = spokenTexts[i].isEmpty()
					  ? "(No spoken text)"
					  : spokenTexts[i];
		cardList->addItem(card + "  —  " + spoken);
	}
	cardList->setCurrentRow(currentParagraph);
	applyCardView();
	csvMode = true;
	autoplayButton->setEnabled(false);
	updateCard();
	QString error;
	saveCollectionRegistry(collectionRegistry, &error);
	controllerPage = currentParagraph /
		ControllerProtocol::CardsPerPage;
	publishControllerState();
}

void FlashCardDock::activateTopicCollection(int index)
{
	stopSpeaking();
	activeTopicCollection = index >= 0 &&
		index < collectionRegistry.topics.size();
	if (!activeTopicCollection)
		return;
	TopicCollection &topic = collectionRegistry.topics[index];
	collectionRegistry.activeKind = "topic";
	collectionRegistry.activeTopic = topic.name;
	cardIds = topic.cardIds;
	cardTexts = topic.cardTexts;
	spokenTexts = topic.spokenTexts;
	currentParagraph =
		qBound(0, topic.selectedIndex, qMax(0, cardTexts.size() - 1));
	setActiveCollectionSelectedIndex(&collectionRegistry, currentParagraph);
	cardList->clear();
	for (int i = 0; i < cardTexts.size(); ++i) {
		QString card = cardTexts[i].isEmpty() ? "(No card text)" : cardTexts[i];
		QString spoken = spokenTexts[i].isEmpty()
					  ? "(No spoken text)"
					  : spokenTexts[i];
		cardList->addItem(card + "  —  " + spoken);
	}
	cardList->setCurrentRow(currentParagraph);
	applyCardView();
	csvMode = true;
	autoplayButton->setEnabled(!cardTexts.isEmpty());
	updateCard();
	QString error;
	saveCollectionRegistry(collectionRegistry, &error);
	controllerPage = currentParagraph /
		ControllerProtocol::CardsPerPage;
	publishControllerState();
}

void FlashCardDock::topicChanged(int index)
{
	if (index < 0)
		return;
	stopSpeaking();
	activateTopicCollection(index);
}

void FlashCardDock::addTopicCsv()
{
	QString fileName = QFileDialog::getOpenFileName(
		this, "Add Topic CSV", {}, "CSV files (*.csv);;All files (*)");
	if (fileName.isEmpty())
		return;
	QString name = QFileInfo(fileName).completeBaseName();
	QString uniqueName = name;
	int suffix = 2;
	while (topicCombo->findText(uniqueName) >= 0)
		uniqueName = name + " (" + QString::number(suffix++) + ")";
	CsvCards cards;
	if (!loadCards(fileName, &cards, this))
		return;
	TopicCollection topic;
	topic.name = uniqueName;
	topic.path = fileName;
	topic.cardIds = cards.cardIds;
	topic.cardTexts = cards.cardTexts;
	topic.spokenTexts = cards.spokenTexts;
	collectionRegistry.topics.append(topic);
	topicCombo->addItem(uniqueName);
	topicCombo->setCurrentIndex(topicCombo->count() - 1);
	QString error;
	saveCollectionRegistry(collectionRegistry, &error);
}

void FlashCardDock::removeTopicCsv()
{
	int index = topicCombo->currentIndex();
	if (index < 0 || index >= collectionRegistry.topics.size())
		return;
	stopSpeaking();
	collectionRegistry.topics.removeAt(index);
	topicCombo->removeItem(index);
	QString error;
	saveCollectionRegistry(collectionRegistry, &error);
	if (!collectionRegistry.topics.isEmpty())
		activateTopicCollection(qBound(0, index,
			collectionRegistry.topics.size() - 1));
	else
		activateCommonCollection();
}

void FlashCardDock::reloadAllCsv()
{
	CollectionRegistry replacement = collectionRegistry;
	QFile commonFile(collectionRegistry.commonPath);
	if (commonFile.exists()) {
		CsvCards cards;
		if (!loadCards(collectionRegistry.commonPath, &cards, this))
			return;
		replacement.commonCardIds = cards.cardIds;
		replacement.commonCardTexts = cards.cardTexts;
		replacement.commonSpokenTexts = cards.spokenTexts;
	}
	for (TopicCollection &topic : replacement.topics) {
		QFile file(topic.path);
		if (!file.exists())
			continue;
		CsvCards cards;
		if (!loadCards(topic.path, &cards, this))
			return;
		topic.cardIds = cards.cardIds;
		topic.cardTexts = cards.cardTexts;
		topic.spokenTexts = cards.spokenTexts;
	}
	restoreCollectionSelections(&replacement, collectionRegistry);
	collectionRegistry = replacement;
	QString error;
	saveCollectionRegistry(collectionRegistry, &error);
	if (collectionRegistry.activeKind == "topic") {
		int index = topicCombo->findText(collectionRegistry.activeTopic);
		if (index >= 0)
			activateTopicCollection(index);
	} else {
		activateCommonCollection();
	}
}

void FlashCardDock::applyCardView()
{
	if (settingsDialog->iconViewEnabled()) {
		cardList->setWordWrap(false);
		cardList->setTextElideMode(Qt::ElideRight);
		cardList->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
		iconWindow->setCards(cardTexts, spokenTexts);
		iconWindow->setSelectedIndex(currentParagraph);
		openIconButton->setEnabled(true);
		if (iconWindow->isVisible()) {
			cardList->hide();
		} else {
			cardList->setViewMode(QListView::IconMode);
			cardList->setResizeMode(QListView::Adjust);
			cardList->setIconSize(
				QSize(AppConstants::IconWidth,
				      AppConstants::IconHeight));
			cardList->setGridSize(
				QSize(AppConstants::IconGridWidth,
				      AppConstants::IconGridHeight));
			cardList->show();
		}
	} else {
		cardList->show();
		openIconButton->setEnabled(false);
		cardList->setViewMode(QListView::ListMode);
		cardList->setWordWrap(true);
		cardList->setTextElideMode(Qt::ElideNone);
		cardList->setResizeMode(QListView::Adjust);
		cardList->setUniformItemSizes(false);
		cardList->setHorizontalScrollBarPolicy(
			Qt::ScrollBarAlwaysOff);
		cardList->setIconSize(QSize(0, 0));
		cardList->setGridSize(QSize());
		iconWindow->hide();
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
		item->setIcon(QIcon());
	}
	cardList->doItemsLayout();
}

void FlashCardDock::selectImportedCard(QListWidgetItem *item)
{
	selectCard(cardList->row(item));
}

void FlashCardDock::doubleClickImportedCard(QListWidgetItem *item)
{
	selectImportedCard(item);
}
