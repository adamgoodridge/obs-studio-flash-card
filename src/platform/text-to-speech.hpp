#pragma once

#include <QString>

#include "app-constants.hpp"

class TextToSpeech {
public:
	static bool speak(const QString &text,
			  int rate = AppConstants::DefaultSpeechRate,
			  const QString &voice = {});
	static void stop();
	static bool isSpeaking();
};
