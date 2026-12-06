#define UNICODE
#define _UNICODE
#include <windows.h>
#include <objbase.h>
#include <cstdint>
#include <string>
#include <vector>
#include <filesystem>
#include <stdexcept>

namespace fs = std::filesystem;
static void readExact(HANDLE f, void *p, DWORD n) {
    DWORD got = 0;
    if (!ReadFile(f, p, n, &got, nullptr) || got != n) throw std::runtime_error("archive");
}
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR arguments, int) {
    fs::path directory;
    HANDLE archive = INVALID_HANDLE_VALUE;
    try {
        wchar_t self[32768], temp[32768], guidText[40];
        if (!GetModuleFileNameW(nullptr, self, 32768) || !GetTempPathW(32768, temp))
            throw std::runtime_error("paths");
        GUID guid;
        if (FAILED(CoCreateGuid(&guid))) throw std::runtime_error("guid");
        StringFromGUID2(guid, guidText, 40);
        directory = fs::path(temp) / (std::wstring(L"JackFrost-") + guidText);
        if (!CreateDirectoryW(directory.c_str(), nullptr)) throw std::runtime_error("temp");
        archive = CreateFileW(self, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        if (archive == INVALID_HANDLE_VALUE) throw std::runtime_error("self");
        LARGE_INTEGER pos;
        pos.QuadPart = -16;
        if (!SetFilePointerEx(archive, pos, nullptr, FILE_END)) throw std::runtime_error("seek");
        char magic[8]; uint64_t offset;
        readExact(archive, magic, 8); readExact(archive, &offset, 8);
        if (std::string(magic, 8) != "JFPACK01") throw std::runtime_error("format");
        pos.QuadPart = offset;
        if (!SetFilePointerEx(archive, pos, nullptr, FILE_BEGIN)) throw std::runtime_error("offset");
        uint32_t count; readExact(archive, &count, 4);
        if (count > 10000) throw std::runtime_error("count");
        std::vector<char> buffer(1024 * 1024);
        for (uint32_t i = 0; i < count; ++i) {
            uint16_t length; uint64_t size;
            readExact(archive, &length, 2);
            if (!length || length > 1000) throw std::runtime_error("name");
            std::string name(length, '\0'); readExact(archive, name.data(), length);
            if (name.find("..") != std::string::npos || name.find(':') != std::string::npos
                || name.front() == '/' || name.front() == '\\') throw std::runtime_error("path");
            readExact(archive, &size, 8);
            fs::path target = directory / fs::path(name);
            fs::create_directories(target.parent_path());
            HANDLE output = CreateFileW(target.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, 0, nullptr);
            if (output == INVALID_HANDLE_VALUE) throw std::runtime_error("output");
            bool ok = true;
            while (size) {
                DWORD chunk = static_cast<DWORD>(size < buffer.size() ? size : buffer.size());
                DWORD written = 0, got = 0;
                if (!ReadFile(archive, buffer.data(), chunk, &got, nullptr) || got != chunk
                    || !WriteFile(output, buffer.data(), chunk, &written, nullptr) || written != chunk) {
                    ok = false; break;
                }
                size -= chunk;
            }
            CloseHandle(output);
            if (!ok) throw std::runtime_error("extract");
        }
        CloseHandle(archive); archive = INVALID_HANDLE_VALUE;
        fs::path application = directory / L"jack-frost.exe";
        std::wstring command = L"\"" + application.wstring() + L"\" " + arguments;
        STARTUPINFOW startup{}; startup.cb = sizeof(startup);
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(application.c_str(), command.data(), nullptr, nullptr, FALSE, 0,
                nullptr, directory.c_str(), &startup, &process)) throw std::runtime_error("launch");
        CloseHandle(process.hThread);
        WaitForSingleObject(process.hProcess, INFINITE);
        DWORD result = 1; GetExitCodeProcess(process.hProcess, &result);
        CloseHandle(process.hProcess);
        std::error_code ignored; fs::remove_all(directory, ignored);
        return static_cast<int>(result);
    } catch (...) {
        if (archive != INVALID_HANDLE_VALUE) CloseHandle(archive);
        std::error_code ignored;
        if (!directory.empty()) fs::remove_all(directory, ignored);
        MessageBoxW(nullptr, L"Não foi possível iniciar Jack Frost. Verifique o espaço livre na pasta temporária e tente novamente.", L"Jack Frost", MB_OK | MB_ICONERROR);
        return 1;
    }
}
