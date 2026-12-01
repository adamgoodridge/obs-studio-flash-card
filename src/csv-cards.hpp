#pragma once

#include <QString>
#include <QStringList>

struct CsvCards {
	QStringList cardTexts;
	QStringList spokenTexts;
};

QStringList parseCsvRow(const QString &line);
CsvCards readCsvCards(const QString &fileName);
