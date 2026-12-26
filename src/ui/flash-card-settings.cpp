#include "flash-card-settings.hpp"
#include "app-constants.hpp"

#include <QComboBox>
#include <QCheckBox>
#include <QLineEdit>
#include <QDebug>
#include <QRegularExpression>
#include <QSettings>
#include <QSpinBox>

namespace {
bool isValidHex(const QString &text)
{
	static const QRegularExpression pattern(AppConstants::HexColourPattern);
	return pattern.match(text).hasMatch();
}

QString hexOrFallback(const QString &text, const QString &fallback)
{
	return isValidHex(text) ? text.toUpper() : fallback;
}
}

FlashCardSettings::FlashCardSettings(QWidget *parent)
	: QDialog(parent)
{
	setWindowTitle(QString(AppConstants::DockTitle) + " Settings");
	setAttribute(Qt::WA_DeleteOnClose, false);
	createControls();
	createLayout();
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
int FlashCardSettings::borderRadius() const { return radiusSpin->value(); }
int FlashCardSettings::autoplayGapMilliseconds() const
{
	return gapSpin->value();
}
bool FlashCardSettings::speakOnSelectEnabled() const
{
	return speakOnSelectCheck->isChecked();
}
void FlashCardSettings::setSpeakOnSelectEnabled(bool enabled)
{
	speakOnSelectCheck->setChecked(enabled);
}
void FlashCardSettings::persistSpeakOnSelect()
{
	QSettings settings(QSettings::IniFormat, QSettings::UserScope,
			   "obs-studio", AppConstants::PluginName);
	settings.setValue("controller/speakOnSelect",
			  speakOnSelectCheck->isChecked());
	settings.sync();
	if (settings.status() != QSettings::NoError)
		qWarning() << "Unable to persist Speak on Select setting";
}
bool FlashCardSettings::isValidTextHex() const
{
	return isValidHex(textHexEdit->text());
}
bool FlashCardSettings::isValidBackgroundHex() const
{
	return isValidHex(backgroundHexEdit->text());
}
QString FlashCardSettings::textHex() const
{
	return hexOrFallback(textHexEdit->text(), AppConstants::DefaultTextHex);
}
QString FlashCardSettings::backgroundHex() const
{
	return hexOrFallback(backgroundHexEdit->text(),
			     AppConstants::DefaultBackgroundHex);
}
QString FlashCardSettings::resolvedTextColor() const
{
	return hexOrFallback(textHexEdit->text(), textColor());
}
QString FlashCardSettings::resolvedBackgroundColor() const
{
	return hexOrFallback(backgroundHexEdit->text(), backgroundColor());
}
