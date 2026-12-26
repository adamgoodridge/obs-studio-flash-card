#include "card-source.hpp"
#include "card-image.hpp"
#include "app-constants.hpp"

#include <obs-frontend-api.h>
#include <obs-module.h>

namespace {

obs_source_t *findOrCreateCard()
{
	obs_source_t *source =
		obs_get_source_by_name(AppConstants::CardSourceName);
	return source ? source : obs_source_create("image_source",
						   AppConstants::CardSourceName,
						   nullptr, nullptr);
}

void removeOldCardItems(obs_scene_t *scene)
{
	for (const char *name :
	     {AppConstants::OldCardTextSourceName,
	      AppConstants::OldCardBackgroundSourceName}) {
		obs_sceneitem_t *item = obs_scene_find_source(scene, name);
		if (item)
			obs_sceneitem_remove(item);
	}
}

void setCardItem(obs_scene_t *scene, obs_source_t *source)
{
	obs_sceneitem_t *item =
		obs_scene_find_source(scene, AppConstants::CardSourceName);
	bool created = !item;
	if (!item)
		item = obs_scene_add(scene, source);
	if (!item || created)
		return;
	struct vec2 pos;
	vec2_set(&pos, 0.0f, 0.0f);
	obs_sceneitem_set_pos(item, &pos);
	obs_sceneitem_set_order(item, OBS_ORDER_MOVE_TOP);
}

void updateAndReleaseCardSource(obs_scene_t *scene, obs_source_t *source,
				const QString &imagePath)
{
	obs_data_t *settings = obs_source_get_settings(source);
	obs_data_set_string(settings, "file", imagePath.toUtf8().constData());
	obs_source_update(source, settings);
	setCardItem(scene, source);
	obs_source_release(source);
	obs_data_release(settings);
}
}

void updateFlashCard(const QString &text, int width, int height,
		     int fontSize, uint32_t foreground,
		     uint32_t background, int borderRadius)
{
	obs_source_t *sceneSource = obs_frontend_get_current_scene();
	if (!sceneSource)
		return;
	obs_scene_t *scene = obs_scene_from_source(sceneSource);
	if (!scene) {
		obs_source_release(sceneSource);
		return;
	}

	removeOldCardItems(scene);
	QString imagePath = renderCardImage(text, width, height,
					    fontSize, foreground, background,
					    borderRadius);
	obs_source_t *source = findOrCreateCard();
	if (source)
		updateAndReleaseCardSource(scene, source, imagePath);
	obs_source_release(sceneSource);
}
