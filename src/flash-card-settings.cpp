#include "flash-card-settings.hpp"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QString>

FlashCardSettings::FlashCardSettings(QWidget *parent)
	: QDialog(parent)
{
	setWindowTitle("Flash Card Settings");
	setAttribute(Qt::WA_DeleteOnClose, false);
	createControls();
	createLayout();
}

void FlashCardSettings::createControls()
{
	widthSpin = new QSpinBox(this);
	widthSpin->setRange(200, 3840);
	widthSpin->setValue(1280);
	heightSpin = new QSpinBox(this);
	heightSpin->setRange(100, 2160);
	heightSpin->setValue(720);
	fontSpin = new QSpinBox(this);
	fontSpin->setRange(12, 200);
	fontSpin->setValue(72);
	rateSpin = new QSpinBox(this);
	rateSpin->setRange(80, 300);
	rateSpin->setValue(180);
	rateSpin->setSuffix(" wpm");
	voiceEdit = new QLineEdit(this);
	textColorCombo = new QComboBox(this);
	backgroundCombo = new QComboBox(this);
	cardViewCombo = new QComboBox(this);
	radiusSpin = new QSpinBox(this);
	radiusSpin->setRange(0, 500);
	radiusSpin->setValue(24);
	radiusSpin->setSuffix(" px");
	textColorCombo->addItems({"White", "Amber", "Red", "Green", "Blue", "Black"});
	backgroundCombo->addItems({"Navy", "Black", "Blue", "Green", "Red", "Amber"});
	cardViewCombo->addItems({"List", "Icons"});
	connect(widthSpin, qOverload<int>(&QSpinBox::valueChanged),
		this, &FlashCardSettings::settingsChanged);
	connect(heightSpin, qOverload<int>(&QSpinBox::valueChanged),
		this, &FlashCardSettings::settingsChanged);
	connect(fontSpin, qOverload<int>(&QSpinBox::valueChanged),
		this, &FlashCardSettings::settingsChanged);
	connect(rateSpin, qOverload<int>(&QSpinBox::valueChanged),
		this, &FlashCardSettings::settingsChanged);
	connect(voiceEdit, &QLineEdit::textChanged,
		this, &FlashCardSettings::settingsChanged);
	connect(textColorCombo, &QComboBox::currentTextChanged,
		this, &FlashCardSettings::settingsChanged);
	connect(backgroundCombo, &QComboBox::currentTextChanged,
		this, &FlashCardSettings::settingsChanged);
	connect(cardViewCombo, &QComboBox::currentTextChanged,
		this, &FlashCardSettings::settingsChanged);
	connect(radiusSpin, qOverload<int>(&QSpinBox::valueChanged),
		this, &FlashCardSettings::settingsChanged);
}

void FlashCardSettings::createLayout()
{
	QFormLayout *form = new QFormLayout();
	form->addRow("Card width", widthSpin);
	form->addRow("Card height", heightSpin);
	form->addRow("Font size", fontSpin);
	form->addRow("Text color", textColorCombo);
	form->addRow("Background", backgroundCombo);
	form->addRow("Speech rate", rateSpin);
	form->addRow("Voice", voiceEdit);
	form->addRow("Card view", cardViewCombo);
	form->addRow("Border radius", radiusSpin);

	QDialogButtonBox *buttons =
		new QDialogButtonBox(QDialogButtonBox::Close, this);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
	QVBoxLayout *layout = new QVBoxLayout(this);
	layout->addLayout(form);
	layout->addWidget(buttons);
}

int FlashCardSettings::cardWidth() const { return widthSpin->value(); }
int FlashCardSettings::cardHeight() const { return heightSpin->value(); }
int FlashCardSettings::fontSize() const { return fontSpin->value(); }
int FlashCardSettings::speechRate() const { return rateSpin->value(); }
QString FlashCardSettings::voice() const { return voiceEdit->text().trimmed(); }
QString FlashCardSettings::textColor() const { return textColorCombo->currentText(); }
QString FlashCardSettings::backgroundColor() const
{
	return backgroundCombo->currentText();
}
bool FlashCardSettings::iconViewEnabled() const
{
	return cardViewCombo->currentText() == "Icons";
}
int FlashCardSettings::borderRadius() const
{
	return radiusSpin->value();
}
