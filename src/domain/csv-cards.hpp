#pragma once

#include <QString>
#include <QStringList>

struct CsvCards {
	QStringList cardIds;
	QStringList cardTexts;
	QStringList spokenTexts;
};

QStringList parseCsvRow(const QString &line);
bool readCsvCards(const QString &fileName, CsvCards *cards, QString *error);
int restoredCardIndex(const CsvCards &previous, int previousIndex,
		      const CsvCards &replacement);
