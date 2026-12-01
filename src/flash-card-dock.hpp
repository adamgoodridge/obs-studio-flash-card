#pragma once

#include <QDockWidget>
#include <QStringList>
#include <QTimer>

class QComboBox;
class QLabel;
class QPushButton;
class QSpinBox;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class FlashCardSettings;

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
	void toggleAutoplay();
	void autoplayNext();

private:
	void createWidgets();
	void createLayout();
	void connectSignals();
	void connectContentSignals();
	void connectCardSignals();
	void rebuildParagraphs();
	void showCurrentParagraph();
	void updateCard();
	void speakText(const QString &text);

	QPushButton *previousButton;
	QPushButton *nextButton;
	QPushButton *speakButton;
	QPushButton *stopButton;
	QPushButton *importCsvButton;
	QPushButton *reloadCsvButton;
	QPushButton *settingsButton;
	QPushButton *autoplayButton;
	QListWidget *cardList;
	FlashCardSettings *settingsDialog;

	QStringList paragraphs;
	int currentParagraph = 0;
	QStringList cardTexts;
	QStringList spokenTexts;
	bool csvMode = false;
	QString csvFilePath;
	QTimer *autoplayTimer;
	bool autoplayRunning = false;
	bool autoplayGapReady = false;
};
