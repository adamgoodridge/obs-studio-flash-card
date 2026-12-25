#include "flash-card-dock.hpp"
#include "flash-card-settings.hpp"
#include "app-constants.hpp"
#include "button-text-constants.hpp"
#include "card-icon-window.hpp"
#include "push-button-builder.hpp"
#include "app-constants.hpp"

#include <QAbstractItemView>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QTimer>
#include <QTabWidget>

void FlashCardDock::createWidgets()
{
	QWidget *container = new QWidget(this);
	container->setObjectName("FlashCardDockContainer");
	setWidget(container);
	PushButtonBuilder dockButtons(container);
	previousButton =
		dockButtons.buildPushButton(ButtonTextConstants::Previous);
	nextButton =
		dockButtons.buildPushButton(ButtonTextConstants::Next);
	speakButton =
		dockButtons.buildPushButton(ButtonTextConstants::Speak);
	stopButton =
		dockButtons.buildPushButton(ButtonTextConstants::Stop);
	settingsButton =
		dockButtons.buildPushButton(ButtonTextConstants::Settings);
	autoplayButton =
		dockButtons.buildPushButton(ButtonTextConstants::Autoplay, true);
	autoplayButton->setEnabled(false);
	openIconButton =
		dockButtons.buildPushButton(ButtonTextConstants::OpenIcons);
	openIconButton->setEnabled(false);
	autoplayTimer = new QTimer(container);
	autoplayTimer->setInterval(AppConstants::AutoplayPollInterval);
	autoplayTimer->setSingleShot(false);
	speechTimer = new QTimer(container);
	speechTimer->setInterval(AppConstants::AutoplayPollInterval);
	speechTimer->setSingleShot(false);
	cardList = new QListWidget(container);
	settingsDialog = new FlashCardSettings(container);
	iconWindow = new CardIconWindow(nullptr);
	collectionTabs = new QTabWidget(container);
	commonTab = new QWidget(collectionTabs);
	topicTab = new QWidget(collectionTabs);
	topicCombo = new QComboBox(topicTab);
	PushButtonBuilder commonButtons(commonTab);
	commonImportButton =
		commonButtons.buildPushButton(ButtonTextConstants::ImportCommonCsv);
	commonReloadButton =
		commonButtons.buildPushButton(ButtonTextConstants::ReloadCommonCsv);
	PushButtonBuilder topicButtons(topicTab);
	topicAddButton =
		topicButtons.buildPushButton(ButtonTextConstants::AddTopicCsv);
	topicRemoveButton =
		topicButtons.buildPushButton(ButtonTextConstants::RemoveTopic);
	topicReloadButton =
		topicButtons.buildPushButton(ButtonTextConstants::ReloadAllCsv);
}

void FlashCardDock::createLayout()
{
	QWidget *container = widget();
	QVBoxLayout *layout = new QVBoxLayout(container);
	configureCardList();
	QHBoxLayout *navigation = new QHBoxLayout();
	navigation->addWidget(previousButton);
	navigation->addWidget(nextButton);
	QHBoxLayout *speech = new QHBoxLayout();
	speech->addWidget(speakButton);
	speech->addWidget(stopButton);

	createCommonLayout();
	createTopicLayout();
	collectionTabs->addTab(commonTab, "Common");
	collectionTabs->addTab(topicTab, "Topics");

	layout->addWidget(settingsButton);
	layout->addWidget(openIconButton);
	layout->addWidget(collectionTabs);
	layout->addLayout(navigation);
	layout->addLayout(speech);
	layout->addStretch();
}

void FlashCardDock::configureCardList()
{
	cardList->setSelectionMode(QAbstractItemView::SingleSelection);
	cardList->setWordWrap(true);
	cardList->setTextElideMode(Qt::ElideNone);
	cardList->setResizeMode(QListView::Adjust);
	cardList->setUniformItemSizes(false);
	cardList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
}

void FlashCardDock::createCommonLayout()
{
	QVBoxLayout *layout = new QVBoxLayout(commonTab);
	layout->addWidget(commonImportButton);
	layout->addWidget(commonReloadButton);
	layout->addWidget(cardList, 1);
}

void FlashCardDock::createTopicLayout()
{
	QVBoxLayout *layout = new QVBoxLayout(topicTab);
	layout->addWidget(topicCombo);
	layout->addWidget(topicAddButton);
	layout->addWidget(topicRemoveButton);
	layout->addWidget(topicReloadButton);
	layout->addWidget(autoplayButton);
	layout->addStretch();
}

