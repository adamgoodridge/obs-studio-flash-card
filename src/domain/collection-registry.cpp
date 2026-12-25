#include "collection-registry.hpp"
#include "app-constants.hpp"
#include "csv-cards.hpp"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

namespace {
QString registryPath()
{
#if defined(__APPLE__)
	QString base = QDir::homePath() +
		"/Library/Application Support/obs-studio/plugin_config";
#elif defined(_WIN32)
	QString base = QStandardPaths::writableLocation(
		QStandardPaths::AppDataLocation);
#else
	QString base = QDir::homePath() + "/.config/obs-studio/plugin_config";
#endif
	QString dir = QDir(base).filePath(AppConstants::PluginName);
	QDir().mkpath(dir);
	return QDir(dir).filePath(AppConstants::CollectionRegistryFileName);
}

bool strictString(const QJsonObject &object, const QString &key,
		  QString *value)
{
	if (!object.contains(key) || !object[key].isString())
		return false;
	*value = object[key].toString();
	return true;
}

QStringList stringArray(const QJsonObject &object, const QString &key)
{
	QStringList values;
	if (!object.contains(key) || !object[key].isArray())
		return values;
	for (const QJsonValue &value : object[key].toArray()) {
		if (value.isString())
			values.append(value.toString());
	}
	return values;
}

QStringList alignedStringArray(const QJsonObject &object, const QString &key,
			       int size)
{
	QStringList values = stringArray(object, key);
	while (values.size() < size)
		values.append(QString());
	while (values.size() > size)
		values.removeLast();
	return values;
}

int integerValue(const QJsonObject &object, const QString &key, int fallback)
{
	return object.contains(key) && object[key].isDouble()
		       ? object[key].toInt()
		       : fallback;
}

const TopicCollection *findTopic(const CollectionRegistry &registry,
				 const QString &name)
{
	for (const TopicCollection &topic : registry.topics) {
		if (topic.name == name)
			return &topic;
	}
	return nullptr;
}

CsvCards cards(const QStringList &ids, const QStringList &texts,
	       const QStringList &spoken)
{
	return {ids, texts, spoken};
}
}

CollectionRegistry loadCollectionRegistry(bool *ok, QString *error)
{
	*ok = true;
	CollectionRegistry registry;
	QString path = registryPath();
	QFile file(path);
	if (!file.exists())
		return registry;
	if (!file.open(QIODevice::ReadOnly)) {
		*ok = false;
		*error = "Unable to open collection registry";
		return registry;
	}

	QJsonParseError parseError;
	QJsonDocument document =
		QJsonDocument::fromJson(file.readAll(), &parseError);
	if (parseError.error != QJsonParseError::NoError) {
		*ok = false;
		*error = "Invalid collection registry JSON";
		return registry;
	}
	QJsonObject root = document.object();
	int schemaVersion = root["schemaVersion"].toInt(-1);
	if ((schemaVersion < 1 ||
	     schemaVersion > AppConstants::CollectionSchemaVersion) ||
	    root["schemaVersion"].type() != QJsonValue::Double) {
		*ok = false;
		*error = "Unsupported collection registry schema";
		return registry;
	}
	strictString(root, "commonPath", &registry.commonPath);
	registry.commonCardTexts = stringArray(root, "commonCardTexts");
	registry.commonSpokenTexts = stringArray(root, "commonSpokenTexts");
	registry.commonCardIds = alignedStringArray(
		root, "commonCardIds", registry.commonCardTexts.size());
	registry.commonSelectedIndex =
		integerValue(root, "commonSelectedIndex", 0);
	strictString(root, "activeKind", &registry.activeKind);
	strictString(root, "activeTopic", &registry.activeTopic);
	registry.activeIndex = integerValue(root, "activeIndex", 0);
	for (const QJsonValue &value : root["topics"].toArray()) {
		QJsonObject topic = value.toObject();
		TopicCollection item;
		strictString(topic, "name", &item.name);
		strictString(topic, "path", &item.path);
		item.cardTexts = stringArray(topic, "cardTexts");
		item.spokenTexts = stringArray(topic, "spokenTexts");
		item.cardIds = alignedStringArray(
			topic, "cardIds", item.cardTexts.size());
		item.selectedIndex = integerValue(topic, "selectedIndex", 0);
		if (!item.name.isEmpty())
			registry.topics.append(item);
	}
	if (schemaVersion < 3) {
		if (registry.activeKind == "common") {
			registry.commonSelectedIndex = registry.activeIndex;
		} else {
			for (TopicCollection &topic : registry.topics) {
				if (topic.name == registry.activeTopic) {
					topic.selectedIndex = registry.activeIndex;
					break;
				}
			}
		}
	}
	return registry;
}

bool saveCollectionRegistry(const CollectionRegistry &registry, QString *error)
{
	QJsonObject root;
	root["schemaVersion"] = AppConstants::CollectionSchemaVersion;
	root["commonPath"] = registry.commonPath;
	root["commonCardIds"] = QJsonArray::fromStringList(
		registry.commonCardIds);
	root["commonCardTexts"] = QJsonArray::fromStringList(
		registry.commonCardTexts);
	root["commonSpokenTexts"] = QJsonArray::fromStringList(
		registry.commonSpokenTexts);
	root["commonSelectedIndex"] = registry.commonSelectedIndex;
	root["activeKind"] = registry.activeKind;
	root["activeTopic"] = registry.activeTopic;
	root["activeIndex"] = activeCollectionSelectedIndex(registry);
	QJsonArray topics;
	for (const TopicCollection &topic : registry.topics) {
		QJsonObject item;
		item["name"] = topic.name;
		item["path"] = topic.path;
		item["cardIds"] = QJsonArray::fromStringList(topic.cardIds);
		item["cardTexts"] = QJsonArray::fromStringList(topic.cardTexts);
		item["spokenTexts"] = QJsonArray::fromStringList(topic.spokenTexts);
		item["selectedIndex"] = topic.selectedIndex;
		topics.append(item);
	}
	root["topics"] = topics;
	QFile file(registryPath());
	if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
		*error = "Unable to save collection registry";
		return false;
	}
	file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
	return true;
}

int activeCollectionSelectedIndex(const CollectionRegistry &registry)
{
	if (registry.activeKind != "topic")
		return registry.commonSelectedIndex;
	const TopicCollection *topic = findTopic(registry, registry.activeTopic);
	return topic ? topic->selectedIndex : registry.activeIndex;
}

void setActiveCollectionSelectedIndex(CollectionRegistry *registry, int index)
{
	if (registry->activeKind != "topic") {
		registry->commonSelectedIndex = index;
	} else {
		for (TopicCollection &topic : registry->topics) {
			if (topic.name == registry->activeTopic) {
				topic.selectedIndex = index;
				break;
			}
		}
	}
	registry->activeIndex = index;
}

void restoreCollectionSelections(CollectionRegistry *replacement,
				 const CollectionRegistry &previous)
{
	replacement->commonSelectedIndex = restoredCardIndex(
		cards(previous.commonCardIds, previous.commonCardTexts,
		      previous.commonSpokenTexts),
		previous.commonSelectedIndex,
		cards(replacement->commonCardIds, replacement->commonCardTexts,
		      replacement->commonSpokenTexts));
	for (TopicCollection &topic : replacement->topics) {
		const TopicCollection *oldTopic = findTopic(previous, topic.name);
		if (!oldTopic) {
			topic.selectedIndex = 0;
			continue;
		}
		topic.selectedIndex = restoredCardIndex(
			cards(oldTopic->cardIds, oldTopic->cardTexts,
			      oldTopic->spokenTexts),
			oldTopic->selectedIndex,
			cards(topic.cardIds, topic.cardTexts, topic.spokenTexts));
	}
	replacement->activeIndex =
		activeCollectionSelectedIndex(*replacement);
}
