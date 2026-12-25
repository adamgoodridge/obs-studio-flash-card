#include "flash-card-settings.hpp"
#include "app-constants.hpp"

#include <QComboBox>
#include <QCheckBox>
#include <QLineEdit>
#include <QDebug>
#include <QRegularExpression>
#include <QSettings>
#include <QSpinBox>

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
	return QRegularExpression("^#[0-9A-Fa-f]{6}$")
		.match(textHexEdit->text()).hasMatch();
}
bool FlashCardSettings::isValidBackgroundHex() const
{
	return QRegularExpression("^#[0-9A-Fa-f]{6}$")
		.match(backgroundHexEdit->text()).hasMatch();
}
QString FlashCardSettings::textHex() const
{
	return isValidTextHex() ? textHexEdit->text().toUpper()
			       : AppConstants::DefaultTextHex;
}
QString FlashCardSettings::backgroundHex() const
{
	return isValidBackgroundHex() ? backgroundHexEdit->text().toUpper()
				      : AppConstants::DefaultBackgroundHex;
}
QString FlashCardSettings::resolvedTextColor() const
{
	return isValidTextHex() ? textHex() : textColor();
}
QString FlashCardSettings::resolvedBackgroundColor() const
{
	return isValidBackgroundHex() ? backgroundHex() : backgroundColor();
}
