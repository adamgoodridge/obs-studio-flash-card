#include "collection-registry.hpp"
#include "app-constants.hpp"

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
	if (root["schemaVersion"].toInt(-1) !=
		    AppConstants::CollectionSchemaVersion ||
	    root["schemaVersion"].type() != QJsonValue::Double) {
		*ok = false;
		*error = "Unsupported collection registry schema";
		return registry;
	}
	strictString(root, "commonPath", &registry.commonPath);
	registry.commonCardTexts = stringArray(root, "commonCardTexts");
	registry.commonSpokenTexts = stringArray(root, "commonSpokenTexts");
	strictString(root, "activeKind", &registry.activeKind);
	strictString(root, "activeTopic", &registry.activeTopic);
	if (root.contains("activeIndex") && root["activeIndex"].isDouble())
		registry.activeIndex = root["activeIndex"].toInt();
	for (const QJsonValue &value : root["topics"].toArray()) {
		QJsonObject topic = value.toObject();
		TopicCollection item;
		strictString(topic, "name", &item.name);
		strictString(topic, "path", &item.path);
		item.cardTexts = stringArray(topic, "cardTexts");
		item.spokenTexts = stringArray(topic, "spokenTexts");
		if (!item.name.isEmpty())
			registry.topics.append(item);
	}
	return registry;
}

bool saveCollectionRegistry(const CollectionRegistry &registry, QString *error)
{
	QJsonObject root;
	root["schemaVersion"] = AppConstants::CollectionSchemaVersion;
	root["commonPath"] = registry.commonPath;
	root["commonCardTexts"] = QJsonArray::fromStringList(
		registry.commonCardTexts);
	root["commonSpokenTexts"] = QJsonArray::fromStringList(
		registry.commonSpokenTexts);
	root["activeKind"] = registry.activeKind;
	root["activeTopic"] = registry.activeTopic;
	root["activeIndex"] = registry.activeIndex;
	QJsonArray topics;
	for (const TopicCollection &topic : registry.topics) {
		QJsonObject item;
		item["name"] = topic.name;
		item["path"] = topic.path;
		item["cardTexts"] = QJsonArray::fromStringList(topic.cardTexts);
		item["spokenTexts"] = QJsonArray::fromStringList(topic.spokenTexts);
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
