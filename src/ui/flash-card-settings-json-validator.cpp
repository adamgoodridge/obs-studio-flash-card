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
		"schemaVersion", "cardWidth", "cardHeight", "fontSize",
		"textHex", "backgroundHex", "borderRadius", "cardView",
		"speechRate", "voice", "autoplayGap"
	};
	for (auto it = root.begin(); it != root.end(); ++it) {
		if (!allowed.contains(it.key()))
			return false;
	}
	return root["schemaVersion"].toInt(-1) ==
		       AppConstants::SettingsSchemaVersion &&
	       validateNumber(root, "cardWidth",
			      AppConstants::MinimumCardWidth,
			      AppConstants::MaximumCardWidth) &&
	       validateNumber(root, "cardHeight",
			      AppConstants::MinimumCardHeight,
			      AppConstants::MaximumCardHeight) &&
	       validateNumber(root, "fontSize",
			      AppConstants::MinimumFontSize,
			      AppConstants::MaximumFontSize) &&
	       validateNumber(root, "borderRadius", 0,
			      AppConstants::MaximumBorderRadius) &&
	       validateNumber(root, "speechRate",
			      AppConstants::MinimumSpeechRate,
			      AppConstants::MaximumSpeechRate) &&
	       validateNumber(root, "autoplayGap",
			      AppConstants::MinimumAutoplayGap,
			      AppConstants::MaximumAutoplayGap) &&
	       validateHex(root, "textHex") &&
	       validateHex(root, "backgroundHex") &&
	       root["cardView"].isString() &&
	       (root["cardView"].toString() == "List" ||
		root["cardView"].toString() == "Icons") &&
	       root["voice"].isString();
}
