#include "Process.hpp"


#ifdef _WIN32
    #include <Windows.h>
#else
    #include <sys/types.h>
    #include <sys/wait.h>
    #include <unistd.h>
#endif

int Process::Execute(const std::filesystem::path& executable,
    const std::vector<std::string>& arguments)
{
#ifdef _WIN32
    std::string commandLine = "\"" + executable.string() + "\"";

    for (const std::string& argument : arguments)
    {
        commandLine += " \"";
        commandLine += argument;
        commandLine += "\"";
    }

    STARTUPINFOA startupInfo{};
    startupInfo.cb = sizeof(startupInfo);

    PROCESS_INFORMATION processInfo{};

    if (!CreateProcessA(
        nullptr,
        commandLine.data(),
        nullptr,
        nullptr,
        FALSE,
        0,
        nullptr,
        nullptr,
        &startupInfo,
        &processInfo))
    {
        return -1;
    }

    WaitForSingleObject(processInfo.hProcess, INFINITE);

    DWORD exitCode = 0;
    GetExitCodeProcess(processInfo.hProcess, &exitCode);

    CloseHandle(processInfo.hThread);
    CloseHandle(processInfo.hProcess);

    return static_cast<int>(exitCode);

#else

    pid_t pid = fork();

    if (pid < 0)
        return -1;

    if (pid == 0)
    {
        std::vector<char*> argv;

        std::string executableString = executable.string();
        argv.push_back(executableString.data());

        std::vector<std::string> argumentStorage = arguments;

        for (std::string& argument : argumentStorage)
            argv.push_back(argument.data());

        argv.push_back(nullptr);

        execvp(executableString.c_str(), argv.data());

        _exit(127);
    }

    int status = 0;

    if (waitpid(pid, &status, 0) < 0)
        return -1;

    if (WIFEXITED(status))
        return WEXITSTATUS(status);

    if (WIFSIGNALED(status))
        return 128 + WTERMSIG(status);

    return -1;

#endif
}

int Process::Execute(const std::string& command)
{
#ifdef _WIN32

    STARTUPINFOA startupInfo{};
    startupInfo.cb = sizeof(startupInfo);

    PROCESS_INFORMATION processInfo{};

    std::string commandLine = "cmd.exe /C " + command;

    if (!CreateProcessA(
        nullptr,
        commandLine.data(),
        nullptr,
        nullptr,
        FALSE,
        0,
        nullptr,
        nullptr,
        &startupInfo,
        &processInfo))
    {
        return -1;
    }

    WaitForSingleObject(processInfo.hProcess, INFINITE);

    DWORD exitCode = 0;
    GetExitCodeProcess(processInfo.hProcess, &exitCode);

    CloseHandle(processInfo.hThread);
    CloseHandle(processInfo.hProcess);

    return static_cast<int>(exitCode);

#else

    pid_t pid = fork();

    if (pid < 0)
        return -1;

    if (pid == 0)
    {
        execl("/bin/sh", "sh", "-c", command.c_str(), nullptr);

        _exit(127);
    }

    int status = 0;

    if (waitpid(pid, &status, 0) < 0)
        return -1;

    if (WIFEXITED(status))
        return WEXITSTATUS(status);

    if (WIFSIGNALED(status))
        return 128 + WTERMSIG(status);

    return -1;

#endif
}