#include "Launcher.h"

#include <cctype>
#include <filesystem>
#include <string>
#include <vector>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include "PrepareRvglLibraries.h"
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

// ============================================================================
// Internal helpers — not exposed to callers
// ============================================================================

namespace {

// Returns the directory portion of a full file path, with no trailing slash.
// "C:\Games\RVGL\rvgl.exe" -> "C:\Games\RVGL"
std::string GetDirectoryFromPath(const std::string& fullPath) {
    const size_t slash = fullPath.find_last_of("\\/");
    return (slash != std::string::npos) ? fullPath.substr(0, slash) : ".";
}


// Builds a null-terminated command line buffer accepted by CreateProcessA.
// CreateProcessA may modify the buffer, so we cannot pass a string literal.
std::string BuildCommandLine(const std::string& exePath, const std::string& extraArgs) {
    // Wrap the exe path in quotes to handle paths with spaces.
    std::string cmd = "\"" + exePath + "\"";
    if (!extraArgs.empty()) {
        cmd += " ";
        cmd += extraArgs;
    }
    return cmd;
}

#if defined(_WIN32)
// Injects a DLL into a running (or suspended) process by the standard
// VirtualAllocEx + WriteProcessMemory + CreateRemoteThread(LoadLibraryA) method.
//
// hProcess must have been opened (or created) with at least:
//   PROCESS_CREATE_THREAD | PROCESS_VM_OPERATION | PROCESS_VM_WRITE
//
// Returns true if LoadLibrary succeeded inside the target process.
bool InjectDll(HANDLE hProcess, const std::string& dllPath) {
    const SIZE_T pathLen = dllPath.size() + 1;  // include null terminator

    // Allocate memory for the DLL path string inside RVGL's address space
    LPVOID remotePath = VirtualAllocEx(
        hProcess, nullptr, pathLen,
        MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);

    if (!remotePath)
        return false;

    // Write the path string into RVGL's memory
    if (!WriteProcessMemory(hProcess, remotePath, dllPath.c_str(), pathLen, nullptr)) {
        VirtualFreeEx(hProcess, remotePath, 0, MEM_RELEASE);
        return false;
    }

    // kernel32.dll is loaded at the same address in every process on the same
    // OS session, so the LoadLibraryA address we look up here is valid to use
    // directly in RVGL's address space.
    HMODULE k32 = GetModuleHandleA("kernel32.dll");
    if (!k32) {
        VirtualFreeEx(hProcess, remotePath, 0, MEM_RELEASE);
        return false;
    }

    auto loadLibraryA = reinterpret_cast<LPTHREAD_START_ROUTINE>(
        GetProcAddress(k32, "LoadLibraryA"));

    if (!loadLibraryA) {
        VirtualFreeEx(hProcess, remotePath, 0, MEM_RELEASE);
        return false;
    }

    // Spin up a thread inside RVGL that calls LoadLibraryA(dllPath).
    // Our DllMain fires and installs hooks before this thread returns.
    HANDLE hRemoteThread = CreateRemoteThread(
        hProcess, nullptr, 0,
        loadLibraryA, remotePath,
        0, nullptr);

    if (!hRemoteThread) {
        VirtualFreeEx(hProcess, remotePath, 0, MEM_RELEASE);
        return false;
    }

    // Block until LoadLibrary (and therefore our DllMain) has finished.
    // RVGL's main thread is still suspended at this point, so there is
    // no race between hook installation and game code executing.
    WaitForSingleObject(hRemoteThread, INFINITE);

    DWORD remoteResult = 0;
    GetExitCodeThread(hRemoteThread, &remoteResult);

    CloseHandle(hRemoteThread);
    VirtualFreeEx(hProcess, remotePath, 0, MEM_RELEASE);

    // LoadLibraryA returns the HMODULE on success, NULL (0) on failure.
    return remoteResult != 0;
}
#endif

#if !defined(_WIN32)
std::string GetBundledRvglPreloads(const std::filesystem::path& exePath, std::string& preloads) {
    int outputPipe[2];
    if (pipe2(outputPipe, O_CLOEXEC) != 0) {
        return std::strerror(errno);
    }
    const pid_t child = fork();
    if (child < 0) {
        const int forkError = errno;
        close(outputPipe[0]);
        close(outputPipe[1]);
        return std::strerror(forkError);
    }
    if (child == 0) {
        close(outputPipe[0]);
        if (dup2(outputPipe[1], STDOUT_FILENO) < 0) {
            _exit(127);
        }
        close(outputPipe[1]);
        execlp("bash", "bash", "-c", kPrepareRvglLibraries, "prepare-rvgl-libraries", exePath.c_str(), nullptr);
        _exit(127);
    }

    close(outputPipe[1]);
    int readError = 0;
    char buffer[128];
    for (;;) {
        const ssize_t size = read(outputPipe[0], buffer, sizeof(buffer));
        if (size > 0) {
            preloads.append(buffer, static_cast<std::size_t>(size));
        } else if (size == 0) {
            break;
        } else if (errno != EINTR) {
            readError = errno;
            break;
        }
    }
    close(outputPipe[0]);

    int status;
    pid_t waited;
    do {
        waited = waitpid(child, &status, 0);
    } while (waited < 0 && errno == EINTR);
    if (waited < 0) {
        return std::strerror(errno);
    }
    if (readError != 0) {
        return std::strerror(readError);
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        return "The library check command failed. See the messages on stderr.";
    }
    return {};
}

std::vector<std::string> SplitExtraArgs(const std::string& args) {
    std::vector<std::string> result;
    std::string current;
    bool inQuotes = false;

    for (char ch : args) {
        if (ch == '"') {
            inQuotes = !inQuotes;
            continue;
        }

        if (!inQuotes && std::isspace(static_cast<unsigned char>(ch))) {
            if (!current.empty()) {
                result.push_back(current);
                current.clear();
            }
            continue;
        }

        current.push_back(ch);
    }

    if (!current.empty()) {
        result.push_back(current);
    }

    return result;
}
#endif

} // anonymous namespace

// ============================================================================
// Public API
// ============================================================================

namespace Launcher {

LaunchResult Launch(const LaunchConfig& config) {
    // --- Validate inputs before touching any OS resources ---

    if (config.rvglExePath.empty())
        return { false, "rvglExePath is empty.", 0 };

    if (config.modLibraryPath.empty())
        return { false, "modLibraryPath is empty.", 0 };

#if defined(_WIN32)
    if (!config.configPath.empty()) {
        SetEnvironmentVariableA("RVGL_RANDOMIZER_CONFIG", config.configPath.c_str());
    }

    // --- Start RVGL suspended so no game code runs before we inject ---

    STARTUPINFOA        si{};
    PROCESS_INFORMATION pi{};
    si.cb = sizeof(si);

    std::string cmdLine = BuildCommandLine(config.rvglExePath, config.extraArgs);

    const std::string workingDir = GetDirectoryFromPath(config.rvglExePath);
    const bool created = CreateProcessA(
        config.rvglExePath.c_str(),  // executable (used to find the binary)
        cmdLine.data(),              // modifiable command line
        nullptr,                     // default process security
        nullptr,                     // default thread security
        false,                       // do not inherit handles
        CREATE_SUSPENDED,            // main thread does not run yet
        nullptr,                     // inherit parent environment
        workingDir.c_str(),          // use RVGL folder as working directory
        &si,
        &pi);

    if (!created) {
        const DWORD err = GetLastError();
        return { false, "CreateProcess failed. Windows error: " + std::to_string(err), 0 };
    }

    // --- Inject the mod while the main thread is still suspended ---

    const bool injected = InjectDll(pi.hProcess, config.modLibraryPath);

    if (!injected) {
        // Don't leave a suspended RVGL process hanging if injection fails.
        TerminateProcess(pi.hProcess, 1);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return { false, "DLL injection failed. Check that the mod library path is correct "
                        "and that the process has sufficient permissions.", 0 };
    }

    // --- Hooks are installed; let RVGL run ---

    ResumeThread(pi.hThread);

    const std::uint32_t pid = pi.dwProcessId;

    // We don't need to track the process after launch —
    // the caller can hold onto the PID if it wants to.
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    return { true, "", pid };
#else
    std::error_code pathError;
    const auto exePath = std::filesystem::absolute(config.rvglExePath, pathError);
    if (pathError) {
        return { false, "Could not resolve the RVGL executable: " + pathError.message(), 0 };
    }
    std::string preloads;
    const std::string libraryError = GetBundledRvglPreloads(exePath, preloads);
    if (!libraryError.empty()) {
        return { false, "Could not check RVGL libraries: " + libraryError, 0 };
    }
    preloads += config.modLibraryPath;
    const char* inherited = std::getenv("LD_PRELOAD");
    const std::string inheritedPreload = inherited ? inherited : "";
    if (!inheritedPreload.empty()) {
        preloads += ":";
        preloads += inheritedPreload;
    }
    const auto workingDir = exePath.parent_path();

    const pid_t child = fork();
    if (child < 0) {
        return { false, "fork failed.", 0 };
    }

    if (child == 0) {
        if (chdir(workingDir.c_str()) != 0) {
            _exit(127);
        }
        setenv("LD_PRELOAD", preloads.c_str(), 1);
        setenv("RVGL_RANDOMIZER_INHERITED_PRELOAD", inheritedPreload.c_str(), 1);
        if (!config.configPath.empty()) {
            setenv("RVGL_RANDOMIZER_CONFIG", config.configPath.c_str(), 1);
        }

        std::vector<std::string> args;
        args.push_back(exePath.string());
        for (const std::string& arg : SplitExtraArgs(config.extraArgs)) {
            args.push_back(arg);
        }

        std::vector<char*> argv;
        argv.reserve(args.size() + 1);
        for (std::string& arg : args) {
            argv.push_back(arg.data());
        }
        argv.push_back(nullptr);

        execv(exePath.c_str(), argv.data());
        _exit(127);
    }

    return { true, "", static_cast<std::uint32_t>(child) };
#endif
}

} // namespace Launcher