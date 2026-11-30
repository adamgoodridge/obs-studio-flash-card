#include "text-to-speech.hpp"

#include <QObject>
#include <QStringList>

#if defined(_WIN32)
#include <windows.h>
#include <sapi.h>
#include <atomic>
#include <windows.h>

static std::atomic<bool> s_windows_speaking{false};
static PROCESS_INFORMATION s_windows_process{};

bool TextToSpeech::speak(const QString &text, int rate, const QString &voice)
{
	(void)voice;
	s_windows_speaking = true;

	QString base64 = QString::fromUtf8(
		text.toUtf8().toBase64());
	int sapiRate = (rate - 180) / 15;
	if (sapiRate < -10)
		sapiRate = -10;
	if (sapiRate > 10)
		sapiRate = 10;

	QString script =
		"Add-Type -AssemblyName System.Speech;"
		"$s=New-Object System.Speech.Synthesis.SpeechSynthesizer;"
		"$s.Rate=" + QString::number(sapiRate) +
		";$bytes=[Convert]::FromBase64String('" + base64 +
		"');$phrase=[Text.Encoding]::UTF8.GetString($bytes);"
		"$s.Speak($phrase)";
	QString command =
		"powershell.exe -NoProfile -NonInteractive -Command \"" +
		script.replace("\"", "\\\"") + "\"";

	STARTUPINFOW si{};
	PROCESS_INFORMATION pi{};
	si.cb = sizeof(si);
	std::wstring commandLine = command.toStdWString();
	if (!CreateProcessW(nullptr, commandLine.data(), nullptr, nullptr,
			    FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
		s_windows_speaking = false;
		return false;
	}
	s_windows_process = pi;
	s_windows_speaking = false;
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
	s_windows_speaking = false;
}

#else
#include <spawn.h>
#include <signal.h>
#include <unistd.h>
#include <cerrno>
#include <mutex>
#include <vector>

extern char **environ;
static pid_t s_pid = -1;
static std::mutex s_pidMutex;

bool TextToSpeech::speak(const QString &text, int rate, const QString &voice)
{
	stop();

	QByteArray utf8 = text.toUtf8();
	std::vector<char *> argv;

#if defined(__APPLE__)
	const char *program = "/usr/bin/say";
	std::string rateArg = std::to_string(rate);
	std::vector<QByteArray> storage;
	storage.push_back(QByteArray(program));
	storage.push_back(QByteArray("-r"));
	storage.push_back(QByteArray(rateArg.c_str()));
	if (!voice.isEmpty()) {
		storage.push_back(QByteArray("-v"));
		storage.push_back(voice.toUtf8());
	}
	storage.push_back(utf8);
	for (QByteArray &item : storage)
		argv.push_back(item.data());
#else
	const char *program = "/usr/bin/espeak-ng";
	if (access(program, X_OK) != 0)
		program = "/usr/bin/espeak";
	std::string rateArg = std::to_string(rate);
	std::vector<QByteArray> storage;
	storage.push_back(QByteArray(program));
	storage.push_back(QByteArray("-s"));
	storage.push_back(QByteArray(rateArg.c_str()));
	storage.push_back(utf8);
	for (QByteArray &item : storage)
		argv.push_back(item.data());
#endif

	argv.push_back(nullptr);
	pid_t pid = -1;
	int result = posix_spawn(&pid, program, nullptr, nullptr, argv.data(),
				 environ);
	if (result != 0)
		return false;

	std::lock_guard<std::mutex> lock(s_pidMutex);
	s_pid = pid;
	return true;
}

void TextToSpeech::stop()
{
	std::lock_guard<std::mutex> lock(s_pidMutex);
	if (s_pid > 0) {
		kill(s_pid, SIGTERM);
		s_pid = -1;
	}
}
#endif
