#include "text-to-speech.hpp"
#include "app-constants.hpp"

#include <QString>

#if defined(_WIN32)
#include <windows.h>

static PROCESS_INFORMATION s_windows_process{};

bool TextToSpeech::speak(const QString &text, int rate, const QString &)
{
	stop();
	QString base64 = QString::fromUtf8(text.toUtf8().toBase64());
	int sapiRate =
		(rate - AppConstants::DefaultSpeechRate) / 15;
	sapiRate = qBound(-10, sapiRate, 10);
	QString script =
		"Add-Type -AssemblyName System.Speech;"
		"$s=New-Object System.Speech.Synthesis.SpeechSynthesizer;"
		"$s.Rate=" + QString::number(sapiRate) +
		";$bytes=[Convert]::FromBase64String('" + base64 +
		"');$s.Speak([Text.Encoding]::UTF8.GetString($bytes))";
	QString command =
		"powershell.exe -NoProfile -NonInteractive -Command \"" +
		script.replace("\"", "\\\"") + "\"";

	STARTUPINFOW si{};
	PROCESS_INFORMATION pi{};
	si.cb = sizeof(si);
	std::wstring commandLine = command.toStdWString();
	if (!CreateProcessW(nullptr, commandLine.data(), nullptr, nullptr,
			    FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi))
		return false;
	s_windows_process = pi;
	return true;
}

void TextToSpeech::stop()
{
	if (s_windows_process.hProcess) {
		TerminateProcess(s_windows_process.hProcess, 0);
		CloseHandle(s_windows_process.hProcess);
		CloseHandle(s_windows_process.hThread);
		s_windows_process = PROCESS_INFORMATION{};
	}
}

bool TextToSpeech::isSpeaking()
{
	if (!s_windows_process.hProcess)
		return false;
	DWORD status = STILL_ACTIVE;
	if (!GetExitCodeProcess(s_windows_process.hProcess, &status))
		status = STILL_ACTIVE;
	if (status == STILL_ACTIVE)
		return true;
	CloseHandle(s_windows_process.hProcess);
	CloseHandle(s_windows_process.hThread);
	s_windows_process = PROCESS_INFORMATION{};
	return false;
}
#endif
