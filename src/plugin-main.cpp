#include <obs-module.h>
#include <obs-frontend-api.h>

#include "flash-card-dock.hpp"

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("obs-flash-card", "en-US")

MODULE_EXPORT const char *obs_module_name(void)
{
	return "Flash Card";
}

MODULE_EXPORT const char *obs_module_description(void)
{
	return "A paragraph reader and on-screen flash card.";
}

bool obs_module_load(void)
{
	FlashCardDock *dock = new FlashCardDock();
	obs_frontend_add_dock_by_id(
		"obs-flash-card-dock", "Flash Card", dock);
	return true;
}
