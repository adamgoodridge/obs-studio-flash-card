#pragma once

#include <QDialog>

class QComboBox;
class QLineEdit;
class QSpinBox;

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

signals:
	void settingsChanged();

private:
	void createControls();
	void createLayout();

	QSpinBox *widthSpin;
	QSpinBox *heightSpin;
	QSpinBox *fontSpin;
	QSpinBox *rateSpin;
	QLineEdit *voiceEdit;
	QComboBox *textColorCombo;
	QComboBox *backgroundCombo;
	QComboBox *cardViewCombo;
	QSpinBox *radiusSpin;
};
