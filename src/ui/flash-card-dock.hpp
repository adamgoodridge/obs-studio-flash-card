#pragma once

#include <QDockWidget>
#include <QStringList>
#include <QTimer>
#include "collection-registry.hpp"

class QComboBox;
class CardIconWindow;
class QLabel;
class QPushButton;
class QSpinBox;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class FlashCardSettings;
class QTabWidget;
class QComboBox;

class FlashCardDock : public QDockWidget {
	Q_OBJECT

public:
	explicit FlashCardDock(QWidget *parent = nullptr);

private slots:
	void previousParagraph();
	void nextParagraph();
	void updatePreview();
	void applyCardView();
	void speakParagraph();
	void stopSpeaking();
	void importCsv();
	void selectImportedCard(QListWidgetItem *item);
	void doubleClickImportedCard(QListWidgetItem *item);
	void openSettings();
	void reloadCsv();
	void importCommonCsv();
	void addTopicCsv();
	void removeTopicCsv();
	void reloadAllCsv();
	void topicChanged(int index);
	void activateCommonCollection();
	void activateTopicCollection(int index);
	void toggleAutoplay();
	void autoplayNext();
	void iconCardSelected(int index);
	void openIconWindow();

private:
	void createWidgets();
	void createLayout();
	void connectSignals();
	void connectContentSignals();
	void connectCardSignals();
	void rebuildParagraphs();
	void updateCard();
	void speakText(const QString &text);

	QPushButton *previousButton;
	QPushButton *nextButton;
	QPushButton *speakButton;
	QPushButton *stopButton;
	QPushButton *settingsButton;
	QPushButton *autoplayButton;
	QPushButton *openIconButton;
	QListWidget *cardList;
	QTabWidget *collectionTabs;
	QWidget *commonTab;
	QWidget *topicTab;
	QComboBox *topicCombo;
	QPushButton *commonImportButton;
	QPushButton *commonReloadButton;
	QPushButton *topicAddButton;
	QPushButton *topicRemoveButton;
	QPushButton *topicReloadButton;
	FlashCardSettings *settingsDialog;
	CardIconWindow *iconWindow;

	QStringList paragraphs;
	int currentParagraph = 0;
	QStringList cardTexts;
	QStringList spokenTexts;
	bool csvMode = false;
	QString csvFilePath;
	QTimer *autoplayTimer;
	bool autoplayRunning = false;
	bool autoplayGapReady = false;
	CollectionRegistry collectionRegistry;
	bool activeTopicCollection = false;
};
