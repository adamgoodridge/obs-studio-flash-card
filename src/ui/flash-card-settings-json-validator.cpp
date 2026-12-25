#include "flash-card-settings-json-validator.hpp"

#include "app-constants.hpp"

#include <QJsonObject>
#include <QRegularExpression>
#include <QStringList>

namespace {
bool validateNumber(const QJsonObject &object, const QString &key,
		    int minimum, int maximum)
{
	if (!object.contains(key) || !object[key].isDouble())
		return false;
	int value = object[key].toInt();
	return value >= minimum && value <= maximum &&
	       object[key].toDouble() == double(value);
}

bool validateHex(const QJsonObject &object, const QString &key)
{
	return object[key].isString() &&
	       QRegularExpression(AppConstants::HexColourPattern)
		       .match(object[key].toString()).hasMatch();
}
}

bool validateSettingsJson(const QJsonObject &root)
{
	static const QStringList allowed = {
		AppConstants::SchemaVersionKey,
		AppConstants::CardWidthKey,
		AppConstants::CardHeightKey,
		AppConstants::FontSizeKey,
		AppConstants::TextHexKey,
		AppConstants::BackgroundHexKey,
		AppConstants::BorderRadiusKey,
		AppConstants::CardViewKey,
		AppConstants::SpeechRateKey,
		AppConstants::VoiceKey,
		AppConstants::AutoplayGapKey,
		AppConstants::SpeakOnSelectKey,
	};
	for (auto it = root.begin(); it != root.end(); ++it) {
		if (!allowed.contains(it.key()))
			return false;
	}
	return root[AppConstants::SchemaVersionKey].toInt(-1) ==
		       AppConstants::SettingsSchemaVersion &&
	       validateNumber(root, AppConstants::CardWidthKey,
			      AppConstants::MinimumCardWidth,
			      AppConstants::MaximumCardWidth) &&
	       validateNumber(root, AppConstants::CardHeightKey,
			      AppConstants::MinimumCardHeight,
			      AppConstants::MaximumCardHeight) &&
	       validateNumber(root, AppConstants::FontSizeKey,
			      AppConstants::MinimumFontSize,
			      AppConstants::MaximumFontSize) &&
	       validateNumber(root, AppConstants::BorderRadiusKey, 0,
			      AppConstants::MaximumBorderRadius) &&
	       validateNumber(root, AppConstants::SpeechRateKey,
			      AppConstants::MinimumSpeechRate,
			      AppConstants::MaximumSpeechRate) &&
	       validateNumber(root, AppConstants::AutoplayGapKey,
			      AppConstants::MinimumAutoplayGap,
			      AppConstants::MaximumAutoplayGap) &&
	       root[AppConstants::SpeakOnSelectKey].isBool() &&
	       validateHex(root, AppConstants::TextHexKey) &&
	       validateHex(root, AppConstants::BackgroundHexKey) &&
	       root[AppConstants::CardViewKey].isString() &&
	       (root[AppConstants::CardViewKey].toString() == "List" ||
		root[AppConstants::CardViewKey].toString() == "Icons") &&
	       root[AppConstants::VoiceKey].isString();
}
