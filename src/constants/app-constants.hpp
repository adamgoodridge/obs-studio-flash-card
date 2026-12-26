#pragma once

// Compatibility umbrella for existing includes.
#include "card-constants.hpp"
#include "timing-constants.hpp"
#include "app-name-constants.hpp"
#include "data-format-constants.hpp"
#include "colour-constants.hpp"
#include "settings-constants.hpp"

namespace AppConstants {
using namespace CardConstants;
using namespace TimingConstants;
using namespace AppNameConstants;
using namespace DataFormatConstants;
using namespace ColourConstants;
using namespace SettingsConstants;

inline constexpr int DefaultCardWidth = CardConstants::DefaultWidth;
inline constexpr int MinimumCardWidth = CardConstants::MinimumWidth;
inline constexpr int MaximumCardWidth = CardConstants::MaximumWidth;
inline constexpr int DefaultCardHeight = CardConstants::DefaultHeight;
inline constexpr int MinimumCardHeight = CardConstants::MinimumHeight;
inline constexpr int MaximumCardHeight = CardConstants::MaximumHeight;

inline constexpr const char *OldCardTextSourceName =
	AppNameConstants::OldTextSourceName;
inline constexpr const char *OldCardBackgroundSourceName =
	AppNameConstants::OldBackgroundSourceName;
}
