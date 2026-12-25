#pragma once

#include <QString>
#include <QStringList>

struct TopicCollection {
	QString name;
	QString path;
	QStringList cardIds;
	QStringList cardTexts;
	QStringList spokenTexts;
	int selectedIndex = 0;
};

struct CollectionRegistry {
	QString commonPath;
	QStringList commonCardIds;
	QStringList commonCardTexts;
	QStringList commonSpokenTexts;
	int commonSelectedIndex = 0;
	QList<TopicCollection> topics;
	QString activeKind = "common";
	QString activeTopic;
	int activeIndex = 0;
};

int activeCollectionSelectedIndex(const CollectionRegistry &registry);
void setActiveCollectionSelectedIndex(CollectionRegistry *registry, int index);
void restoreCollectionSelections(CollectionRegistry *replacement,
				 const CollectionRegistry &previous);
CollectionRegistry loadCollectionRegistry(bool *ok, QString *error);
bool saveCollectionRegistry(const CollectionRegistry &registry, QString *error);
