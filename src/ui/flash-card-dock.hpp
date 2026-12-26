#pragma once

#include <QDockWidget>
#include <QJsonObject>
#include <QStringList>
#include <QTimer>
#include "collection-registry.hpp"
#include "controller-protocol.hpp"

class QComboBox;
class CardIconWindow;
class QLabel;
class QPushButton;
class QSpinBox;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class FlashCardSettings;
class StreamDeckServer;
class QTabWidget;

class FlashCardDock : public QDockWidget {
	Q_OBJECT

public:
	explicit FlashCardDock(QWidget *parent = nullptr);
	bool speakOnSelectEnabled() const;
	void setSpeakOnSelectEnabled(bool enabled);

signals:
	void speakOnSelectChanged(bool enabled);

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
	void speechStateTick();
	void iconCardSelected(int index);
	void openIconWindow();

private:
	void createWidgets();
	void createLayout();
	void configureCardList();
	void createCommonLayout();
	void createTopicLayout();
	void connectSignals();
	void connectContentSignals();
	void connectCardSignals();
	void rebuildParagraphs();
	void populateCardList();
	void finishCollectionUpdate();
	void updateCard();
	void speakText(const QString &text);
	void stopAutoplay();
	void selectCard(int index);
	void publishControllerState();
	QJsonObject controllerStateSnapshot();
	bool applyControllerCommand(const ControllerProtocol::Command &command,
				    QString *error);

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
	StreamDeckServer *controllerServer = nullptr;

	QStringList paragraphs;
	int currentParagraph = 0;
	QStringList cardIds;
	QStringList cardTexts;
	QStringList spokenTexts;
	bool csvMode = false;
	QString csvFilePath;
	QTimer *autoplayTimer;
	QTimer *speechTimer;
	bool autoplayRunning = false;
	bool autoplayGapReady = false;
	bool cardSpeechPlaying = false;
	CollectionRegistry collectionRegistry;
	bool activeTopicCollection = false;
	int controllerPage = 0;
	bool controllerCommandInProgress = false;
};
