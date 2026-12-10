#pragma once

#include <QString>
#include <QStringList>

struct TopicCollection {
	QString name;
	QString path;
	QStringList cardTexts;
	QStringList spokenTexts;
};

struct CollectionRegistry {
	QString commonPath;
	QStringList commonCardTexts;
	QStringList commonSpokenTexts;
	QList<TopicCollection> topics;
	QString activeKind = "common";
	QString activeTopic;
	int activeIndex = 0;
};

CollectionRegistry loadCollectionRegistry(bool *ok, QString *error);
bool saveCollectionRegistry(const CollectionRegistry &registry, QString *error);
