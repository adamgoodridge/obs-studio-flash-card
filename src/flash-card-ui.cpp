#include "flash-card-dock.hpp"
#include "flash-card-settings.hpp"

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

void FlashCardDock::createWidgets()
{
	QWidget *container = new QWidget(this);
	container->setObjectName("FlashCardDockContainer");
	setWidget(container);
	previousButton = new QPushButton("Previous", container);
	nextButton = new QPushButton("Next", container);
	speakButton = new QPushButton("Speak", container);
	stopButton = new QPushButton("Stop", container);
	importCsvButton = new QPushButton("Import CSV", container);
	reloadCsvButton = new QPushButton("Reload CSV", container);
	reloadCsvButton->setEnabled(false);
	settingsButton = new QPushButton("Settings", container);
	autoplayButton = new QPushButton("Autoplay", container);
	autoplayButton->setCheckable(true);
	autoplayButton->setEnabled(false);
	autoplayTimer = new QTimer(container);
	autoplayTimer->setInterval(100);
	autoplayTimer->setSingleShot(false);
	cardList = new QListWidget(container);
	settingsDialog = new FlashCardSettings(container);
}

void FlashCardDock::createLayout()
{
	QWidget *container = widget();
	QVBoxLayout *layout = new QVBoxLayout(container);
	cardList->setMaximumHeight(240);
	cardList->setSelectionMode(QAbstractItemView::SingleSelection);
	QHBoxLayout *navigation = new QHBoxLayout();
	navigation->addWidget(previousButton);
	navigation->addWidget(nextButton);
	QHBoxLayout *speech = new QHBoxLayout();
	speech->addWidget(speakButton);
	speech->addWidget(stopButton);
	layout->addWidget(importCsvButton);
	layout->addWidget(reloadCsvButton);
	layout->addWidget(settingsButton);
	layout->addWidget(autoplayButton);
	layout->addWidget(cardList);
	layout->addLayout(navigation);
	layout->addLayout(speech);
	layout->addStretch();
}

