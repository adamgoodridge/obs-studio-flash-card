#include "csv-cards.hpp"
#include "app-constants.hpp"

#include <QFile>
#include <QSet>
#include <QTextStream>

namespace {
QStringList parseCsvRow(const QString &line, bool *valid)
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
	*valid = !quoted;
	return fields;
}

int nearestIndex(int previousIndex, int size)
{
	if (size == 0)
		return 0;
	return qBound(0, previousIndex, size - 1);
}
}

QStringList parseCsvRow(const QString &line)
{
	bool valid;
	return parseCsvRow(line, &valid);
}

bool readCsvCards(const QString &fileName, CsvCards *cards, QString *error)
{
	*cards = {};
	QFile file(fileName);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
		*error = "Unable to open CSV file";
		return false;
	}

	QTextStream stream(&file);
	stream.setEncoding(QStringConverter::Utf8);
	QStringList lines;
	while (!stream.atEnd())
		lines.append(stream.readLine());
	if (lines.isEmpty()) {
		*error = "CSV file has no header";
		return false;
	}

	lines[0].remove(QChar(0xfeff));
	bool valid;
	QStringList header = parseCsvRow(lines[0], &valid);
	if (!valid || header.isEmpty()) {
		*error = "CSV header is malformed";
		return false;
	}
	int cardColumn =
		header.indexOf(AppConstants::CardCsvTextColumn, 0);
	int textColumn =
		header.indexOf(AppConstants::CardCsvSpokenColumn, 0);
	int idColumn = header.indexOf(AppConstants::CardCsvIdColumn, 0);
	cardColumn = cardColumn < 0 ? 0 : cardColumn;
	textColumn = textColumn < 0 ? (header.size() > 1 ? 1 : 0) : textColumn;
	QSet<QString> cardIds;

	for (int row = 1; row < lines.size(); ++row) {
		if (lines[row].trimmed().isEmpty())
			continue;
		QStringList fields = parseCsvRow(lines[row], &valid);
		if (!valid) {
			*error = QString("Malformed CSV row %1").arg(row + 1);
			return false;
		}
		QString id =
			idColumn >= 0 && idColumn < fields.size()
				? fields[idColumn]
				: QString();
		QString card = cardColumn < fields.size() ? fields[cardColumn] : QString();
		QString spoken = textColumn < fields.size() ? fields[textColumn] : QString();
		if (!id.isEmpty() && cardIds.contains(id)) {
			*error = QString("Duplicate Card-Id on CSV row %1").arg(row + 1);
			return false;
		}
		if (!id.isEmpty())
			cardIds.insert(id);
		if (!card.isEmpty() || !spoken.isEmpty()) {
			cards->cardIds.append(id);
			cards->cardTexts.append(card);
			cards->spokenTexts.append(spoken);
		}
	}
	return true;
}

int restoredCardIndex(const CsvCards &previous, int previousIndex,
		      const CsvCards &replacement)
{
	int fallback = nearestIndex(previousIndex, replacement.cardTexts.size());
	if (previousIndex < 0 || previousIndex >= previous.cardTexts.size())
		return fallback;

	QString previousId = previousIndex < previous.cardIds.size()
				     ? previous.cardIds[previousIndex]
				     : QString();
	if (!previousId.isEmpty()) {
		int index = replacement.cardIds.indexOf(previousId);
		return index >= 0 ? index : fallback;
	}

	int closest = -1;
	int closestDistance = 0;
	for (int index = 0; index < replacement.cardTexts.size(); ++index) {
		if (replacement.cardTexts[index] !=
			    previous.cardTexts[previousIndex] ||
		    index >= replacement.spokenTexts.size() ||
		    previousIndex >= previous.spokenTexts.size() ||
		    replacement.spokenTexts[index] !=
			    previous.spokenTexts[previousIndex]) {
			continue;
		}
		int distance = qAbs(index - previousIndex);
		if (closest < 0 || distance < closestDistance) {
			closest = index;
			closestDistance = distance;
		}
	}
	return closest >= 0 ? closest : fallback;
}
