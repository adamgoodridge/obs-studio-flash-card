#include "preset-colours.hpp"
#include "app-constants.hpp"

#include <QHash>

namespace {
const QHash<QString, uint32_t> presetColours = {
	{"Amber", AppConstants::AmberArgb},
	{"Red", AppConstants::RedArgb},
	{"Green", AppConstants::GreenArgb},
	{"Blue", AppConstants::BlueArgb},
	{"White", AppConstants::WhiteArgb},
	{"Black", AppConstants::BlackArgb},
	{"Navy", AppConstants::NavyArgb},
};
}

uint32_t presetColour(const QString &name)
{
	return presetColours.value(name, AppConstants::NavyArgb);
}
