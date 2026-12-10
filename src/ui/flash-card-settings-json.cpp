#include "flash-card-settings.hpp"
#include "app-constants.hpp"
#include "flash-card-settings-json-validator.hpp"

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
	widthSpin->setValue(root["cardWidth"].toInt());
	heightSpin->setValue(root["cardHeight"].toInt());
	fontSpin->setValue(root["fontSize"].toInt());
	radiusSpin->setValue(root["borderRadius"].toInt());
	rateSpin->setValue(root["speechRate"].toInt());
	gapSpin->setValue(root["autoplayGap"].toInt());
	textHexEdit->setText(root["textHex"].toString().toUpper());
	backgroundHexEdit->setText(root["backgroundHex"].toString().toUpper());
	cardViewCombo->setCurrentText(root["cardView"].toString());
	voiceEdit->setText(root["voice"].toString());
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
	root["schemaVersion"] = AppConstants::SettingsSchemaVersion;
	root["cardWidth"] = cardWidth();
	root["cardHeight"] = cardHeight();
	root["fontSize"] = fontSize();
	root["textHex"] = isValidTextHex()
				  ? textHex()
				  : QString(AppConstants::DefaultTextHex);
	root["backgroundHex"] = isValidBackgroundHex()
					? backgroundHex()
					: QString(AppConstants::DefaultBackgroundHex);
	root["borderRadius"] = borderRadius();
	root["cardView"] = iconViewEnabled() ? "Icons" : "List";
	root["speechRate"] = speechRate();
	root["voice"] = voice();
	root["autoplayGap"] = autoplayGapMilliseconds();
	QFile file(fileName);
	if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
		QMessageBox::warning(this, "Settings",
			"Unable to export settings.");
		return;
	}
	file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
}
