#include "kerosene.h"
#include "story_saves.h"

#include <algorithm>
#include <cstring>
#include <filesystem>

namespace storySaves {
namespace {
struct Pending {
    HANDLE child = nullptr;
    std::wstring reply;
    std::string slot;
};
Pending pending;
std::vector<Entry> saves;
std::vector<std::string> queued;
std::wstring source;

std::wstring tempName() {
    wchar_t folder[MAX_PATH] = {}, name[MAX_PATH] = {};
    const auto length = GetTempPathW(MAX_PATH, folder);
    if (!length || length >= MAX_PATH || !GetTempFileNameW(folder, L"vct", 0, name)) return {};
    return name;
}

std::wstring helperPath() {
    HMODULE module = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&helperPath), &module)) return {};
    const auto resource = FindResourceW(module, MAKEINTRESOURCEW(101), MAKEINTRESOURCEW(10));
    if (!resource) return {};
    const auto loaded = LoadResource(module, resource);
    const auto* data = loaded ? LockResource(loaded) : nullptr;
    const DWORD size = SizeofResource(module, resource);
    if (!data || !size) return {};
    const auto path = util::dataDir() + L"story-import-0.10.14.exe";
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file != INVALID_HANDLE_VALUE) {
        DWORD written = 0;
        const bool ok = WriteFile(file, data, size, &written, nullptr) && written == size;
        CloseHandle(file);
        if (!ok) {
            DeleteFileW(path.c_str());
            return {};
        }
        return path;
    }
    const DWORD attrs = GetFileAttributesW(path.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))) return {};
    file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file == INVALID_HANDLE_VALUE) return {};
    LARGE_INTEGER length{};
    bool good = GetFileSizeEx(file, &length) && length.QuadPart == size;
    if (good) {
        std::vector<char> bytes(size);
        DWORD read = 0;
        good = ReadFile(file, bytes.data(), size, &read, nullptr) && read == size &&
               std::memcmp(data, bytes.data(), size) == 0;
    }
    CloseHandle(file);
    return good ? path : std::wstring();
}

std::wstring quote(const std::wstring& argument) {
    std::wstring result = L"\"";
    size_t slashes = 0;
    for (wchar_t c : argument) {
        if (c == L'\\') {
            ++slashes;
            continue;
        }
        result.append(c == L'"' ? 2 * slashes + 1 : slashes, L'\\');
        result += c;
        slashes = 0;
    }
    result.append(2 * slashes, L'\\');
    return result + L'"';
}

std::wstring rootPath() {
    std::wstring path(32768, L'\0');
    const auto count = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (!count || count >= path.size()) return {};
    path.resize(count);
    return std::filesystem::path(path).parent_path().wstring();
}

std::wstring resultPath() { return util::dataDir() + L"story-import.log"; }

bool start(const std::wstring& reply, const std::string& slot, const std::vector<std::wstring>& args) {
    const auto program = helperPath();
    if (program.empty()) return false;
    std::wstring command = quote(program);
    for (const auto& arg : args) command += L" " + quote(arg);
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(program.c_str(), command.data(), nullptr, nullptr, FALSE,
                        CREATE_NO_WINDOW | CREATE_BREAKAWAY_FROM_JOB, nullptr, nullptr, &startup, &process) &&
        !CreateProcessW(program.c_str(), command.data(), nullptr, nullptr, FALSE,
                        CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process)) return false;
    CloseHandle(process.hThread);
    pending = {process.hProcess, reply, slot};
    return true;
}

const char* failure(const std::string& code) {
    if (code == "save_occupied") return "Save slot already occupied";
    if (code == "save_profile") return "No VODKA save profile found";
    if (code == "save_format") return "No compatible manual saves in this ZIP";
    if (code == "running") return "Close VODKA before the save can be added";
    return "Could not import the story save";
}
}

const std::vector<Entry>& entries() { return saves; }

bool browse(bool persian) {
    if (pending.child) return false;
    const auto reply = tempName();
    if (reply.empty()) return false;
    if (start(reply, {}, {L"--pick", persian ? L"fa" : L"en", reply})) return true;
    DeleteFileW(reply.c_str());
    return false;
}

bool queue(const Entry& entry) {
    if (source.empty() || pending.child || std::find(queued.begin(), queued.end(), entry.slot) != queued.end()) return false;
    const auto root = rootPath();
    const auto reply = tempName();
    if (root.empty() || reply.empty()) return false;
    if (start(reply, entry.slot, {L"--queue", root, source, entry.id, std::to_wstring(GetCurrentProcessId()), reply, resultPath()}))
        return true;
    DeleteFileW(reply.c_str());
    return false;
}

const char* poll() {
    if (!pending.child) return nullptr;
    const bool exited = WaitForSingleObject(pending.child, 0) == WAIT_OBJECT_0;
    if (!exited && pending.slot.empty()) return nullptr;
    const auto lines = util::readLines(pending.reply);
    if (!exited && (lines.empty() || lines.front() != "queued")) return nullptr;
    const auto slot = pending.slot;
    CloseHandle(pending.child);
    DeleteFileW(pending.reply.c_str());
    pending = {};
    if (lines.empty()) return "Could not import the story save";
    if (lines.front() == "queued") {
        queued.push_back(slot);
        return "Save queued. Quit VODKA to add it";
    }
    if (lines.front() == "cancel") return "Save selection cancelled";
    if (lines.front().compare(0, 6, "error\t") == 0) return failure(lines.front().substr(6));
    if (lines.front() != "ok" || lines.size() < 3) return "Could not import the story save";
    std::vector<Entry> loaded;
    for (size_t i = 2; i < lines.size(); ++i) {
        const auto fields = util::split(lines[i], '\t');
        if (fields.size() == 4) loaded.push_back({util::toWide(fields[0]), fields[1], fields[2], fields[3]});
    }
    if (loaded.empty()) return "No compatible manual saves in this ZIP";
    saves = std::move(loaded);
    source = util::toWide(lines[1]);
    return "Choose a save and press Enter";
}

const char* lastResult() {
    const auto lines = util::readLines(resultPath());
    if (lines.empty()) return "No completed save imports yet";
    const auto fields = util::split(lines.back(), '\t');
    if (fields.size() != 2) return "Could not import the story save";
    return fields[0] == "ok" ? "Save added to Load Game" : failure(fields[1]);
}
}
