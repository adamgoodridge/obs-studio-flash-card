#pragma once

#include <QDockWidget>

class QComboBox;
class QLabel;
class QPushButton;
class QSpinBox;
class QTextEdit;
class QLineEdit;
class QCheckBox;
class QListWidget;
class QListWidgetItem;

class FlashCardDock : public QDockWidget {
	Q_OBJECT

public:
	explicit FlashCardDock(QWidget *parent = nullptr);

private slots:
	void previousParagraph();
	void nextParagraph();
	void updatePreview();
	void speakParagraph();
	void stopSpeaking();
	void updateCardFromEditor();
	void updateCardSync(bool enabled);
	void importCsv();
	void selectImportedCard(QListWidgetItem *item);
	void doubleClickImportedCard(QListWidgetItem *item);

private:
	void rebuildParagraphs();
	void showCurrentParagraph();
	void updateCard();

	QTextEdit *paragraphEditor;
	QTextEdit *cardEditor;
	QLabel *paragraphStatus;
	QPushButton *previousButton;
	QPushButton *nextButton;
	QPushButton *speakButton;
	QPushButton *stopButton;
	QPushButton *importCsvButton;
	QListWidget *cardList;
	QSpinBox *cardWidth;
	QSpinBox *cardHeight;
	QSpinBox *fontSize;
	QSpinBox *rate;
	QLineEdit *voice;
	QComboBox *textColor;
	QComboBox *backgroundColor;
	QCheckBox *syncCardText;

	QStringList paragraphs;
	int currentParagraph = 0;
	QStringList cardTexts;
	QStringList spokenTexts;
	bool csvMode = false;
};
