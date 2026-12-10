#include "text-to-speech.hpp"

#include <QString>
#include <QByteArray>

#include <spawn.h>
#include <signal.h>
#include <unistd.h>
#include <mutex>
#include <string>
#include <vector>
#include <sys/wait.h>

extern char **environ;
static pid_t s_pid = -1;
static std::mutex s_pidMutex;

#if !defined(_WIN32)
bool TextToSpeech::speak(const QString &text, int rate, const QString &voice)
{
	stop();
	const char *program = "/usr/bin/say";
	std::vector<QByteArray> storage;
	storage.push_back(QByteArray(program));
#if defined(__APPLE__)
	storage.push_back(QByteArray("-r"));
	storage.push_back(QByteArray(std::to_string(rate).c_str()));
	if (!voice.isEmpty()) {
		storage.push_back(QByteArray("-v"));
		storage.push_back(voice.toUtf8());
	}
#else
	program = "/usr/bin/espeak-ng";
	if (access(program, X_OK) != 0)
		program = "/usr/bin/espeak";
	storage.push_back(QByteArray("-s"));
	storage.push_back(QByteArray(std::to_string(rate).c_str()));
#endif
	storage.push_back(text.toUtf8());

	std::vector<char *> argv;
	for (QByteArray &item : storage)
		argv.push_back(item.data());
	argv.push_back(nullptr);

	pid_t pid = -1;
	if (posix_spawn(&pid, program, nullptr, nullptr, argv.data(), environ) != 0)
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

bool TextToSpeech::isSpeaking()
{
	std::lock_guard<std::mutex> lock(s_pidMutex);
	if (s_pid <= 0)
		return false;
	int status = 0;
	pid_t result = waitpid(s_pid, &status, WNOHANG);
	if (result == s_pid) {
		s_pid = -1;
		return false;
	}
	return result == 0;
}
#endif
