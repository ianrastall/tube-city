#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <winver.h>
#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// The Windows preset embeds a Godot pack. Skip unfinished exports and other tools.
bool complete_game(const fs::path& file) {
    const DWORD size = GetFileVersionInfoSizeW(file.c_str(), nullptr);
    std::vector<BYTE> data(size);
    if (!size || !GetFileVersionInfoW(file.c_str(), 0, size, data.data())) return false;
    struct Language { WORD language, codepage; };
    Language* languages = nullptr;
    UINT bytes = 0;
    if (!VerQueryValueW(data.data(), L"\\VarFileInfo\\Translation",
                       reinterpret_cast<void**>(&languages), &bytes) || bytes < sizeof(Language)) return false;
    wchar_t key[80];
    swprintf_s(key, L"\\StringFileInfo\\%04x%04x\\ProductName", languages->language, languages->codepage);
    wchar_t* product = nullptr;
    if (!VerQueryValueW(data.data(), key, reinterpret_cast<void**>(&product), &bytes)
        || !product || wcscmp(product, L"Tube City") != 0) return false;

    HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER length{}, pos{};
    pos.QuadPart = -12;
    long long pack = 0;
    DWORD tag = 0, n = 0;
    constexpr DWORD gdpc = 0x43504447;
    bool valid = GetFileSizeEx(h, &length) && SetFilePointerEx(h, pos, nullptr, FILE_END)
        && ReadFile(h, &pack, 8, &n, nullptr) && n == 8 && pack > 4 && pack < length.QuadPart - 12
        && ReadFile(h, &tag, 4, &n, nullptr) && n == 4 && tag == gdpc;
    if (valid) {
        pos.QuadPart -= pack;
        valid = SetFilePointerEx(h, pos, nullptr, FILE_END)
            && ReadFile(h, &tag, 4, &n, nullptr) && n == 4 && tag == gdpc;
    }
    CloseHandle(h);
    return valid;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    wchar_t self[32768];
    GetModuleFileNameW(nullptr, self, 32768);
    const auto folder = fs::path(self).parent_path();
    fs::path latest;
    auto timestamp = fs::file_time_type::min();
    std::error_code error;
    for (const auto& entry : fs::directory_iterator(folder, error)) {
        const auto& path = entry.path();
        if (_wcsicmp(path.extension().c_str(), L".exe") || path == self
            || !entry.is_regular_file(error) || entry.is_symlink(error)) continue;
        const auto modified = entry.last_write_time(error);
        if (error || modified < timestamp || !complete_game(path)) continue;
        if (modified > timestamp || path > latest) {
            latest = path;
            timestamp = modified;
        }
    }
    if (!latest.empty()) {
        STARTUPINFOW start{sizeof(start)};
        PROCESS_INFORMATION process{};
        if (CreateProcessW(latest.c_str(), nullptr, nullptr, nullptr, FALSE, 0, nullptr,
                           folder.c_str(), &start, &process)) {
            CloseHandle(process.hThread);
            CloseHandle(process.hProcess);
            return 0;
        }
    }
    MessageBoxW(nullptr, L"Could not start a complete Tube City build. Export the Windows Desktop preset into the build folder.", L"Tube City", MB_ICONERROR);
    return 1;
}
