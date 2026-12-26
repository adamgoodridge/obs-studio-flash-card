#pragma once

#include <QDialog>

class QComboBox;
class QCheckBox;
class QLineEdit;
class QSpinBox;
class QPushButton;

class FlashCardSettings : public QDialog {
	Q_OBJECT
public:
	explicit FlashCardSettings(QWidget *parent = nullptr);

	int cardWidth() const;
	int cardHeight() const;
	int fontSize() const;
	int speechRate() const;
	QString voice() const;
	QString textColor() const;
	QString backgroundColor() const;
	bool iconViewEnabled() const;
	int borderRadius() const;
	int autoplayGapMilliseconds() const;
	bool speakOnSelectEnabled() const;
	void setSpeakOnSelectEnabled(bool enabled);
	bool isValidTextHex() const;
	bool isValidBackgroundHex() const;
	QString textHex() const;
	QString backgroundHex() const;
	QString resolvedTextColor() const;
	QString resolvedBackgroundColor() const;
	void importFromFile();
	void exportToFile();

signals:
	void settingsChanged();
	void speakOnSelectChanged(bool enabled);

private:
	void createControls();
	void createLayout();
	void createControlLists();
	void setControlValidators();
	void connectControlSignals();
	void persistSpeakOnSelect();

	QSpinBox *widthSpin;
	QSpinBox *heightSpin;
	QSpinBox *fontSpin;
	QSpinBox *rateSpin;
	QLineEdit *voiceEdit;
	QComboBox *textColorCombo;
	QComboBox *backgroundCombo;
	QComboBox *cardViewCombo;
	QSpinBox *radiusSpin;
	QSpinBox *gapSpin;
	QCheckBox *speakOnSelectCheck;
	QLineEdit *textHexEdit;
	QLineEdit *backgroundHexEdit;
	QPushButton *importButton;
	QPushButton *exportButton;
};
