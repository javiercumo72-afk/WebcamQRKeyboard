#include "StartupManager.h"

#include <cstring>

namespace webcam_qr {

namespace {

constexpr const char* kRunKeyPath = "Software\\Microsoft\\Windows\\CurrentVersion\\Run";

void quoteCommandLine(const char* executablePath, char* output, DWORD outputSize) {
    if (outputSize == 0) {
        return;
    }

    output[0] = '\0';
    strcat_s(output, outputSize, "\"");
    strcat_s(output, outputSize, executablePath);
    strcat_s(output, outputSize, "\"");
}

} // namespace

bool StartupManager::currentExecutablePath(char* buffer, DWORD bufferSize) const {
    const DWORD size = GetModuleFileNameA(nullptr, buffer, bufferSize);
    if (size == 0 || size >= bufferSize) {
        lastError_ = GetLastError();
        if (lastError_ == ERROR_SUCCESS) {
            lastError_ = ERROR_INSUFFICIENT_BUFFER;
        }
        return false;
    }

    lastError_ = ERROR_SUCCESS;
    return true;
}

bool StartupManager::openRunKey(REGSAM access, HKEY& key) const {
    const LSTATUS status = RegCreateKeyExA(
        HKEY_CURRENT_USER,
        kRunKeyPath,
        0,
        nullptr,
        REG_OPTION_NON_VOLATILE,
        access,
        nullptr,
        &key,
        nullptr);

    if (status != ERROR_SUCCESS) {
        lastError_ = static_cast<DWORD>(status);
        return false;
    }

    lastError_ = ERROR_SUCCESS;
    return true;
}

bool StartupManager::readRunValue(char* buffer, DWORD bufferSize, DWORD& valueType) const {
    HKEY key = nullptr;
    if (!openRunKey(KEY_QUERY_VALUE, key)) {
        return false;
    }

    DWORD valueSize = bufferSize;
    const LSTATUS status = RegQueryValueExA(
        key,
        kRunValueName,
        nullptr,
        &valueType,
        reinterpret_cast<LPBYTE>(buffer),
        &valueSize);

    RegCloseKey(key);

    if (status != ERROR_SUCCESS) {
        lastError_ = static_cast<DWORD>(status);
        return false;
    }

    if (bufferSize > 0) {
        buffer[bufferSize - 1] = '\0';
    }

    lastError_ = ERROR_SUCCESS;
    return true;
}

bool StartupManager::isEnabled() const {
    char executablePath[MAX_PATH]{};
    if (!currentExecutablePath(executablePath, static_cast<DWORD>(sizeof(executablePath)))) {
        return false;
    }

    char expectedCommand[MAX_PATH + 2]{};
    quoteCommandLine(
        executablePath,
        expectedCommand,
        static_cast<DWORD>(sizeof(expectedCommand)));

    char storedCommand[MAX_PATH + 64]{};
    DWORD valueType = 0;
    if (!readRunValue(
            storedCommand,
            static_cast<DWORD>(sizeof(storedCommand)),
            valueType)) {
        return false;
    }

    return valueType == REG_SZ && strcmp(storedCommand, expectedCommand) == 0;
}

bool StartupManager::setEnabled(bool enabled) {
    HKEY key = nullptr;
    if (!openRunKey(KEY_SET_VALUE, key)) {
        return false;
    }

    LSTATUS status = ERROR_SUCCESS;

    if (enabled) {
        char executablePath[MAX_PATH]{};
        if (!currentExecutablePath(executablePath, static_cast<DWORD>(sizeof(executablePath)))) {
            RegCloseKey(key);
            return false;
        }

        char command[MAX_PATH + 2]{};
        quoteCommandLine(executablePath, command, static_cast<DWORD>(sizeof(command)));

        status = RegSetValueExA(
            key,
            kRunValueName,
            0,
            REG_SZ,
            reinterpret_cast<const BYTE*>(command),
            static_cast<DWORD>(strlen(command) + 1));
    } else {
        status = RegDeleteValueA(key, kRunValueName);
        if (status == ERROR_FILE_NOT_FOUND) {
            status = ERROR_SUCCESS;
        }
    }

    RegCloseKey(key);

    if (status != ERROR_SUCCESS) {
        lastError_ = static_cast<DWORD>(status);
        return false;
    }

    lastError_ = ERROR_SUCCESS;
    return true;
}

DWORD StartupManager::lastError() const {
    return lastError_;
}

} // namespace webcam_qr
