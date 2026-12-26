#include "flash-card-settings.hpp"
#include "app-constants.hpp"
#include "flash-card-settings-json-validator.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QMessageBox>
#include <QSpinBox>

void FlashCardSettings::importFromFile()
{
	QString fileName = QFileDialog::getOpenFileName(
		this, "Import Settings", {}, "JSON files (*.json)");
	if (fileName.isEmpty())
		return;
	QFile file(fileName);
	if (!file.open(QIODevice::ReadOnly)) {
		QMessageBox::warning(this, "Settings",
			"Unable to open settings file.");
		return;
	}
	QJsonParseError parseError;
	QJsonDocument document =
		QJsonDocument::fromJson(file.readAll(), &parseError);
	if (parseError.error != QJsonParseError::NoError ||
	    !validateSettingsJson(document.object())) {
		QMessageBox::warning(this, "Settings",
			"Invalid JSON settings file.");
		return;
	}
	QJsonObject root = document.object();
	widthSpin->setValue(root[AppConstants::CardWidthKey].toInt());
	heightSpin->setValue(root[AppConstants::CardHeightKey].toInt());
	fontSpin->setValue(root[AppConstants::FontSizeKey].toInt());
	radiusSpin->setValue(root[AppConstants::BorderRadiusKey].toInt());
	rateSpin->setValue(root[AppConstants::SpeechRateKey].toInt());
	gapSpin->setValue(root[AppConstants::AutoplayGapKey].toInt());
	speakOnSelectCheck->setChecked(
		root[AppConstants::SpeakOnSelectKey].toBool());
	textHexEdit->setText(
		root[AppConstants::TextHexKey].toString().toUpper());
	backgroundHexEdit->setText(
		root[AppConstants::BackgroundHexKey].toString().toUpper());
	cardViewCombo->setCurrentText(
		root[AppConstants::CardViewKey].toString());
	voiceEdit->setText(root[AppConstants::VoiceKey].toString());
	settingsChanged();
}

void FlashCardSettings::exportToFile()
{
	QString fileName = QFileDialog::getSaveFileName(
		this, "Export Settings", AppConstants::SettingsFileName,
		"JSON files (*.json)");
	if (fileName.isEmpty())
		return;
	QJsonObject root;
	root[AppConstants::SchemaVersionKey] =
		AppConstants::SettingsSchemaVersion;
	root[AppConstants::CardWidthKey] = cardWidth();
	root[AppConstants::CardHeightKey] = cardHeight();
	root[AppConstants::FontSizeKey] = fontSize();
	root[AppConstants::TextHexKey] = isValidTextHex()
				  ? textHex()
				  : QString(AppConstants::DefaultTextHex);
	root[AppConstants::BackgroundHexKey] = isValidBackgroundHex()
					? backgroundHex()
					: QString(AppConstants::DefaultBackgroundHex);
	root[AppConstants::BorderRadiusKey] = borderRadius();
	root[AppConstants::CardViewKey] =
		iconViewEnabled() ? "Icons" : "List";
	root[AppConstants::SpeechRateKey] = speechRate();
	root[AppConstants::VoiceKey] = voice();
	root[AppConstants::AutoplayGapKey] = autoplayGapMilliseconds();
	root[AppConstants::SpeakOnSelectKey] = speakOnSelectEnabled();
	QFile file(fileName);
	if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
		QMessageBox::warning(this, "Settings",
			"Unable to export settings.");
		return;
	}
	file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
}
