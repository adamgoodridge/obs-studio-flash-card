#include "card-text.hpp"

#include <QFont>
#include <QFontMetrics>
#include <QStringList>

namespace {
QStringList wrapText(const QString &text, int width, int fontSize)
{
	QFontMetrics metrics(QFont("Arial", fontSize));
	QStringList result;
	for (const QString &line : text.split('\n')) {
		QString wrapped;
		for (const QString &word : line.split(' ', Qt::KeepEmptyParts)) {
			QString candidate =
				wrapped.isEmpty() ? word : wrapped + ' ' + word;
			if (!wrapped.isEmpty() &&
			    metrics.horizontalAdvance(candidate) > width) {
				wrapped += '\n';
				wrapped += word;
			} else {
				wrapped = candidate;
			}
		}
		result.append(wrapped);
	}
	return result;
}
}

QString centerCardText(const QString &text, int width, int fontSize)
{
	QFontMetrics metrics(QFont("Arial", fontSize));
	int spaceWidth = qMax(1, metrics.horizontalAdvance(' '));
	QString result;
	QStringList lines = wrapText(text, width, fontSize);
	for (int i = 0; i < lines.size(); ++i) {
		int lineWidth = metrics.horizontalAdvance(lines[i]);
		int spaces = qMax(0, (width - lineWidth) / (2 * spaceWidth));
		result += QString(spaces, ' ') + lines[i];
		if (i + 1 < lines.size())
			result += '\n';
	}
	return result;
}
