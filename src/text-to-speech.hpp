#pragma once

#include <QString>

class TextToSpeech {
public:
	static bool speak(const QString &text, int rate = 180,
			  const QString &voice = {});
	static void stop();
	static bool isSpeaking();
};
