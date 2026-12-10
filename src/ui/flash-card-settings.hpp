#pragma once

#include <QDialog>

class QComboBox;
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

private:
	void createControls();
	void createLayout();
	void createControlLists();
	void setControlValidators();
	void connectControlSignals();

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
	QLineEdit *textHexEdit;
	QLineEdit *backgroundHexEdit;
	QPushButton *importButton;
	QPushButton *exportButton;
};
