#include "osci_UpdateRestart.h"

#if JUCE_LINUX
#include <cerrno>
#include <csignal>
#include <ctime>
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace osci {

bool UpdateRestart::available(const juce::File& executable) {
#if JUCE_LINUX
    return juce::JUCEApplicationBase::isStandaloneApp() && executable.existsAsFile();
#else
    juce::ignoreUnused(executable);
    return false;
#endif
}

bool UpdateRestart::restart(const juce::File& executable) {
#if JUCE_LINUX
    auto* app = juce::JUCEApplicationBase::getInstance();
    if (app == nullptr || !available(executable) || !launchAfterExit(executable, static_cast<int>(getpid()))) {
        return false;
    }
    app->systemRequestedQuit();
    return true;
#else
    juce::ignoreUnused(executable);
    return false;
#endif
}

bool UpdateRestart::launchAfterExit(const juce::File& executable, int pid, int timeoutSeconds) {
#if JUCE_LINUX
    if (!executable.existsAsFile() || pid <= 0) {
        return false;
    }
    // Everything the helper needs is made before forking: a copy of a
    // threaded process may only make async-signal-safe calls.
    const auto path = executable.getFullPathName().toStdString();
    const auto status = "/proc/" + std::to_string(pid) + "/stat";
    const auto checks = std::max(1, timeoutSeconds) * 10;
    const auto first = fork();
    if (first < 0) {
        return false;
    }
    if (first == 0) {
        // Forked twice, so the helper belongs to no one here and leaves no
        // zombie behind.
        if (fork() != 0) {
            _exit(0);
        }
        setsid();
        // The new app inherits none of this one's files, devices or sockets.
        for (int descriptor = 3; descriptor < 1024; ++descriptor) {
            close(descriptor);
        }
        // Gone once it no longer exists, or exists only to be reaped.
        const auto running = [&] {
            if (kill(pid, 0) != 0 && errno == ESRCH) {
                return false;
            }
            const auto file = open(status.c_str(), O_RDONLY);
            if (file < 0) {
                return false;
            }
            char text[512];
            const auto length = read(file, text, sizeof(text) - 1);
            close(file);
            if (length <= 0) {
                return false;
            }
            // "pid (name) state ...": the state follows the name's last ')'.
            for (auto index = length - 1; index > 0; --index) {
                if (text[index] == ')') {
                    return index + 2 < length && text[index + 2] != 'Z';
                }
            }
            return true;
        };
        const timespec pause {0, 100000000};
        for (int check = 0; running(); ++check) {
            if (check == checks) {
                _exit(1);
            }
            nanosleep(&pause, nullptr);
        }
        char* const arguments[] = {const_cast<char*>(path.c_str()), nullptr};
        execv(path.c_str(), arguments);
        _exit(1);
    }
    int ignored = 0;
    waitpid(first, &ignored, 0);
    return true;
#else
    juce::ignoreUnused(executable, pid, timeoutSeconds);
    return false;
#endif
}

juce::String UpdateRestart::restartWhat(const juce::String& productName, bool canRestart, bool runningAsPlugin) {
    if (canRestart) {
        return "Restart";
    }
    return runningAsPlugin ? juce::String("Restart your plugin host") : "Restart " + productName;
}

juce::String UpdateRestart::installedDetail(const juce::String& productName, const juce::String& version, bool canRestart, bool runningAsPlugin) {
    return "Version " + version + " is installed. " + restartWhat(productName, canRestart, runningAsPlugin) + " to use it.";
}

} // namespace osci
