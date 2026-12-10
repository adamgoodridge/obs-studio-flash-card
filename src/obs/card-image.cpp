#include "card-image.hpp"
#include "app-constants.hpp"

#include <QDir>
#include <QImage>
#include <QPainter>
#include <QStandardPaths>

namespace {
QColor rgbColor(uint32_t value)
{
	return QColor((value >> 16) & 0xff,
		      (value >> 8) & 0xff,
		      value & 0xff);
}
}

QString renderCardImage(const QString &text, int width, int height,
			int fontSize, uint32_t foreground,
			uint32_t background, int borderRadius)
{
	QImage image(width, height, QImage::Format_RGBA8888);
	image.fill(Qt::transparent);
	QPainter painter(&image);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setRenderHint(QPainter::TextAntialiasing);
	int radius = qBound(0, borderRadius, qMin(width, height) / 2);
	painter.setPen(Qt::NoPen);
	painter.setBrush(rgbColor(background));
	painter.drawRoundedRect(image.rect(), radius, radius);
	painter.setPen(rgbColor(foreground));
	painter.setFont(QFont("Arial", fontSize));
	painter.drawText(image.rect().adjusted(40, 40, -40, -40),
			 Qt::AlignCenter | Qt::TextWordWrap, text);
	painter.end();

	QString directory = QStandardPaths::writableLocation(
		QStandardPaths::TempLocation);
	QDir().mkpath(directory);
	QString path = directory + "/" + AppConstants::CardImageFileName;
	image.save(path, "PNG");
	return path;
}
