#include "csv-cards.hpp"
#include "app-constants.hpp"

#include <QFile>
#include <QTextStream>

QStringList parseCsvRow(const QString &line)
{
	QStringList fields;
	QString field;
	bool quoted = false;
	for (int i = 0; i < line.size(); ++i) {
		QChar ch = line[i];
		if (ch == '"') {
			if (quoted && i + 1 < line.size() && line[i + 1] == '"') {
				field += '"';
				++i;
			} else {
				quoted = !quoted;
			}
		} else if (ch == ',' && !quoted) {
			fields.append(field.trimmed());
			field.clear();
		} else {
			field += ch;
		}
	}
	fields.append(field.trimmed());
	return fields;
}

CsvCards readCsvCards(const QString &fileName)
{
	CsvCards cards;
	QFile file(fileName);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
		return cards;

	QTextStream stream(&file);
	stream.setEncoding(QStringConverter::Utf8);
	QStringList lines;
	while (!stream.atEnd())
		lines.append(stream.readLine());
	if (lines.isEmpty())
		return cards;

	lines[0].remove(QChar(0xfeff));
	QStringList header = parseCsvRow(lines[0]);
	int cardColumn =
		header.indexOf(AppConstants::CardCsvTextColumn, 0);
	int textColumn =
		header.indexOf(AppConstants::CardCsvSpokenColumn, 0);
	cardColumn = cardColumn < 0 ? 0 : cardColumn;
	textColumn = textColumn < 0 ? (header.size() > 1 ? 1 : 0) : textColumn;

	for (int row = 1; row < lines.size(); ++row) {
		if (lines[row].trimmed().isEmpty())
			continue;
		QStringList fields = parseCsvRow(lines[row]);
		QString card = cardColumn < fields.size() ? fields[cardColumn] : QString();
		QString spoken = textColumn < fields.size() ? fields[textColumn] : QString();
		if (!card.isEmpty() || !spoken.isEmpty()) {
			cards.cardTexts.append(card);
			cards.spokenTexts.append(spoken);
		}
	}
	return cards;
}
