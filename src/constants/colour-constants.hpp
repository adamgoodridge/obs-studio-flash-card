#pragma once

#include <cstdint>

namespace ColourConstants {
inline constexpr const char *DefaultTextHex = "#FFFFFF";
inline constexpr const char *DefaultBackgroundHex = "#111827";
inline constexpr const char *IconTextHex = "#FFFFFF";
inline constexpr const char *IconAccentHex = "#60A5FA";
inline constexpr const char *InvalidFieldHex = "#D32F2F";
inline constexpr const char *HexColourPattern = "^#[0-9A-Fa-f]{6}$";
inline constexpr uint32_t AmberArgb = 0xFFF59E0B;
inline constexpr uint32_t RedArgb = 0xFFF87171;
inline constexpr uint32_t GreenArgb = 0xFF34D399;
inline constexpr uint32_t BlueArgb = 0xFF60A5FA;
inline constexpr uint32_t WhiteArgb = 0xFFFFFFFF;
inline constexpr uint32_t BlackArgb = 0xFF000000;
inline constexpr uint32_t NavyArgb = 0xFF111827;
inline constexpr uint32_t OpaqueAlphaMask = 0xFF000000;

inline constexpr const char *TextPresetNames[] = {
	"White", "Amber", "Red", "Green", "Blue", "Black"
};
inline constexpr const char *BackgroundPresetNames[] = {
	"Navy", "Black", "Blue", "Green", "Red", "Amber"
};
}
