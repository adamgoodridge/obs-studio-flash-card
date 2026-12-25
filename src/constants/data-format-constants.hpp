#pragma once

namespace DataFormatConstants {
inline constexpr int SettingsSchemaVersion = 2;
inline constexpr int CollectionSchemaVersion = 3;
inline constexpr const char *CollectionRegistryFileName = "collections.json";
inline constexpr const char *SettingsFileName =
	"obs-flash-card-settings.json";
inline constexpr const char *CardCsvTextColumn = "Flash-Card-Text";
inline constexpr const char *CardCsvSpokenColumn = "Text";
inline constexpr const char *CardCsvIdColumn = "Card-Id";
}
