#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <optional>

namespace util {

struct DiskSpace {
    uintmax_t capacity = 0;
    uintmax_t free = 0;
    uintmax_t available = 0;
    bool ok = false;
};

struct VolumeInfo {
    std::string root;   // e.g. "D:\\" or "/mnt/data"
    std::string label;  // short label for UI
    DiskSpace space;
};

// Free/capacity for the volume containing `path` (path need not exist yet -
// uses the existing parent / drive root).
DiskSpace diskSpace(const std::string& path);

// Fixed/removable volumes suitable as movie library targets.
std::vector<VolumeInfo> listVolumes();


std::string urlEncode(const std::string& s);
std::string buildQuery(const std::map<std::string, std::string>& params);
std::vector<std::string> split(const std::string& s, char sep);
std::string trim(const std::string& s);
bool iequals(const std::string& a, const std::string& b);
std::string yearOf(const std::string& date);           // "2024-05-10" -> "2024"
std::string formatDate(const std::string& iso);        // locale-aware date from ISO
inline std::string formatDatePl(const std::string& iso) { return formatDate(iso); }
std::string runtimeStr(int minutes);                   // 142 -> "2h 22m"
std::string moneyStr(double v);                        // 1234567 -> "$1,234,567"
std::string numberK(double v);                         // 45600 -> "45.6k"
bool containsCI(const std::string& hay, const std::string& needle);
std::string lower(std::string s);
std::string appDataPath(const std::string& file);
std::string readFile(const std::string& path);
bool writeFile(const std::string& path, const std::string& data);

// Windows MAX_PATH bypass: prefix with \\?\ (no-op elsewhere). Use for
// filesystem ops on deep torrent trees; strip again before UI / players.
std::string longPath(const std::string& path);
std::string nativePath(const std::string& path);

// Normalize text to UTF-8 (NapiProjekt / legacy SRT are often Windows-1250).
// Returns true if the string was converted (or already valid UTF-8).
bool isValidUtf8(const std::string& s);
std::string toUtf8(const std::string& bytes);
// Rewrite path in place when it is not UTF-8. Returns true if changed.
bool ensureUtf8File(const std::string& path);
std::string exeDir();

// Shared data root (fonts, icons, images). Resolves installed /usr/share/tezeusz
// as well as the compile-time APP_ASSET_DIR used for local builds.
std::string assetDir();
// Translation JSON directory (…/locales).
std::string localeDir();
// Directory containing libvlc.dll + plugins (Windows). Empty if not found.
// On Linux playback uses system libvlc via soname; this may still be empty.
std::string libvlcDir();

} // namespace util
