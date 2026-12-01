#pragma once

#include <QString>
#include <cstdint>

void updateFlashCard(const QString &text, int width, int height,
		     int fontSize, uint32_t foreground,
		     uint32_t background, int borderRadius);
