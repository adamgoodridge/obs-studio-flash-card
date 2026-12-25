#include "flash-card-settings.hpp"
#include "app-constants.hpp"
#include "button-text-constants.hpp"
#include "push-button-builder.hpp"

#include <QComboBox>
#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSettings>
#include <QSpinBox>

void FlashCardSettings::createControls()
{
	widthSpin = new QSpinBox(this);
	widthSpin->setRange(AppConstants::MinimumCardWidth,
			    AppConstants::MaximumCardWidth);
	widthSpin->setValue(AppConstants::DefaultCardWidth);
	heightSpin = new QSpinBox(this);
	heightSpin->setRange(AppConstants::MinimumCardHeight,
			     AppConstants::MaximumCardHeight);
	heightSpin->setValue(AppConstants::DefaultCardHeight);
	fontSpin = new QSpinBox(this);
	fontSpin->setRange(AppConstants::MinimumFontSize,
			   AppConstants::MaximumFontSize);
	fontSpin->setValue(AppConstants::DefaultFontSize);
	rateSpin = new QSpinBox(this);
	rateSpin->setRange(AppConstants::MinimumSpeechRate,
			   AppConstants::MaximumSpeechRate);
	rateSpin->setValue(AppConstants::DefaultSpeechRate);
	rateSpin->setSuffix(" wpm");
	voiceEdit = new QLineEdit(this);
	textColorCombo = new QComboBox(this);
	backgroundCombo = new QComboBox(this);
	cardViewCombo = new QComboBox(this);
	radiusSpin = new QSpinBox(this);
	radiusSpin->setRange(0, AppConstants::MaximumBorderRadius);
	radiusSpin->setValue(AppConstants::DefaultBorderRadius);
	radiusSpin->setSuffix(" px");
	gapSpin = new QSpinBox(this);
	gapSpin->setRange(AppConstants::MinimumAutoplayGap,
			  AppConstants::MaximumAutoplayGap);
	gapSpin->setSingleStep(AppConstants::AutoplayGapStep);
	gapSpin->setValue(AppConstants::DefaultAutoplayGap);
	gapSpin->setSuffix(" ms");
	speakOnSelectCheck = new QCheckBox("Speak selected card", this);
	QSettings settings(QSettings::IniFormat, QSettings::UserScope,
			   "obs-studio", AppConstants::PluginName);
	speakOnSelectCheck->setChecked(
		settings.value("controller/speakOnSelect", true).toBool());
	textHexEdit = new QLineEdit(AppConstants::DefaultTextHex, this);
	backgroundHexEdit =
		new QLineEdit(AppConstants::DefaultBackgroundHex, this);
	PushButtonBuilder settingsButtons(this);
	importButton =
		settingsButtons.buildPushButton(ButtonTextConstants::ImportSettings);
	exportButton =
		settingsButtons.buildPushButton(ButtonTextConstants::ExportSettings);
	createControlLists();
	setControlValidators();
	connectControlSignals();
}

void FlashCardSettings::createControlLists()
{
	for (const char *name : AppConstants::TextPresetNames)
		textColorCombo->addItem(name);
	for (const char *name : AppConstants::BackgroundPresetNames)
		backgroundCombo->addItem(name);
	cardViewCombo->addItems({"List", "Icons"});
}

void FlashCardSettings::setControlValidators()
{
	QRegularExpression hexPattern(AppConstants::HexColourPattern);
	textHexEdit->setValidator(
		new QRegularExpressionValidator(hexPattern, textHexEdit));
	backgroundHexEdit->setValidator(
		new QRegularExpressionValidator(hexPattern, backgroundHexEdit));
}

void FlashCardSettings::connectControlSignals()
{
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
	connect(gapSpin, qOverload<int>(&QSpinBox::valueChanged),
		this, &FlashCardSettings::settingsChanged);
	connect(speakOnSelectCheck, &QCheckBox::toggled,
		this, [this](bool enabled) {
			persistSpeakOnSelect();
			emit speakOnSelectChanged(enabled);
			emit settingsChanged();
		});
	connect(textHexEdit, &QLineEdit::textChanged,
		this, [this]() {
			textHexEdit->setStyleSheet(isValidTextHex() ? QString() :
				QString("border: 1px solid ") +
				AppConstants::InvalidFieldHex + ";");
			settingsChanged();
		});
	connect(backgroundHexEdit, &QLineEdit::textChanged,
		this, [this]() {
			backgroundHexEdit->setStyleSheet(isValidBackgroundHex() ?
				QString() : QString("border: 1px solid ") +
				AppConstants::InvalidFieldHex + ";");
			settingsChanged();
		});
	connect(importButton, &QPushButton::clicked,
		this, &FlashCardSettings::importFromFile);
	connect(exportButton, &QPushButton::clicked,
		this, &FlashCardSettings::exportToFile);
}
