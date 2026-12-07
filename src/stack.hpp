#pragma once
#include "tmdb.hpp"
#include "i18n.hpp"
#include <string>
#include <vector>

// All-in-one download stack inside this app (no Prowlarr / Radarr / qBittorrent / aria2 required).
// Indexers: selectable public sources (no API keys) · Engine: libtorrent · Library: local folders.
namespace stack {

enum class ReqStatus {
    Pending = 0,
    Searching,
    Downloading,
    Importing,
    Available,
    Failed,
    Declined
};

// App card/button status: 0 = can request, 1 = in progress, 2 = failed (retry), 3 = available
inline int uiStatus(ReqStatus s) {
    switch (s) {
    case ReqStatus::Available: return 3;
    case ReqStatus::Failed: return 2;
    case ReqStatus::Declined: return 0;
    default: return 1;
    }
}

inline const char* statusLabel(ReqStatus s) {
    switch (s) {
    case ReqStatus::Pending: return i18n::tr("status.pending");
    case ReqStatus::Searching: return i18n::tr("status.searching");
    case ReqStatus::Downloading: return i18n::tr("status.downloading");
    case ReqStatus::Importing: return i18n::tr("status.importing");
    case ReqStatus::Available: return i18n::tr("status.available");
    case ReqStatus::Failed: return i18n::tr("status.failed");
    case ReqStatus::Declined: return i18n::tr("status.declined");
    }
    return "?";
}

struct StackConfig {
    std::string moviesPath;                 // primary write target for movies
    std::string tvPath;                     // primary write target for TV
    std::vector<std::string> moviesPathsExtra; // legacy / extra roots (still scanned)
    std::vector<std::string> tvPathsExtra;
    std::string downloadPath;               // staging / SSD cache before import
    int minSeeders = 2;
    std::string preferredQuality = "1080p";
    bool autoStart = true;       // start torrent download after request
    bool autoUpdate = true;      // background app update check/download
    int downloadCacheMaxGb = 40; // prune staging after import; 0 = keep forever
    std::string uiLanguage = "en";

    // Public torrent indexers (no API keys / no login). User can toggle in Settings.
    bool providerApibay = true;       // The Pirate Bay (apibay.org)
    bool providerYts = true;          // YTS mirrors (movies)
    bool providerNyaa = true;         // Nyaa.si (anime)
    bool providerEztv = true;         // EZTV (TV / IMDb)
    bool providerSolid = true;        // SolidTorrents
    bool providerTorrentsCsv = true;  // torrents-csv.com dump
    bool providerTorrentio = true;    // Torrentio Stremio addon (needs IMDb)
    bool providerKnaben = true;       // Knaben meta-search
    bool providerAnimeTosho = true;   // AnimeTosho RSS

    // Bazarr-like subtitles (OpenSubtitles.com)
    bool subsAuto = true;
    std::string subsPreferredLang = "en"; // ISO 639-1; EN always downloaded too
    std::string subsApiKey;
    std::string subsUsername;
    std::string subsPassword;

    // AI lector (Piper TTS voice-over from subtitles)
    bool lectorEnabled = false;
    std::string lectorVoiceId = "pl_PL-bass-high"; // deep HQ Polish by default
    // Synthesis load: "normal" (default/as-now), "medium" (~50% cores), "hard" (100%)
    std::string lectorSpeed = "normal";

    // Advanced (nerds)
    int uiTargetFps = 60;       // 30 / 60 / 120 / 0 = uncapped
    bool uiVsync = true;        // glfwSwapInterval
    bool showFpsOverlay = false;
    bool showDebugHud = false;  // FPS + Δt + jobs + peers
    bool imageP2p = true;       // poster P2P swarm (imgswarm)
    bool imageFetchPreferP2p = false; // false = HTTP first, true = P2P first (when imageP2p on)
    uint64_t imageP2pSentTotal = 0; // lifetime posters fully uploaded to peers

    static StackConfig& get();
    void load();
    void save() const;

    // All movie/TV roots (primary first, then extras) - used by library scan/delete.
    std::vector<std::string> allMoviesPaths() const;
    std::vector<std::string> allTvPaths() const;
    // Move previous primary into extras when switching write disk.
    void setMoviesPath(const std::string& path);
    void setTvPath(const std::string& path);
};

struct MediaRequest {
    std::string id;
    MediaType mediaType = MediaType::Movie;
    int tmdbId = 0;
    std::string title;
    std::string originalTitle; // English / original - used for indexer search (Radarr-style)
    std::string year;
    std::string imdbId;
    std::vector<int> seasons;
    std::vector<int> episodes; // optional; when set with a single season → SxxEyy search
    std::string preferredQuality; // "any" | "720p" | "1080p" | "2160p" (empty = stack default)
    ReqStatus status = ReqStatus::Pending;
    std::string message;
    std::string releaseTitle;
    std::string magnetOrUrl;
    std::string torrentHash;
    std::string libraryPath;
    double progress = 0;
    int64_t createdAt = 0;
    int64_t updatedAt = 0;
};

// One indexer hit (Radarr-style interactive search row).
struct ReleaseHit {
    std::string title;
    std::string magnet;
    std::string quality; // e.g. "1080p"
    std::string indexer; // provider id shown in UI
    int seeders = 0;
    int score = 0;
    int64_t sizeBytes = 0;
};

void init();
void shutdown();
void tick();

std::string requestMedia(const Details& d, const std::vector<int>& seasons = {},
                         const std::string& preferredQuality = {},
                         const std::vector<int>& episodes = {});
std::string requestMedia(MediaType type, int tmdbId, const std::string& title,
                         const std::string& year, const std::string& imdbId = {},
                         const std::vector<int>& seasons = {},
                         const std::string& originalTitle = {},
                         const std::string& preferredQuality = {},
                         const std::vector<int>& episodes = {});

// Grab a specific release (skips auto search). Used by interactive search.
std::string requestWithRelease(MediaType type, int tmdbId, const std::string& title,
                               const std::string& year, const std::string& imdbId,
                               const std::vector<int>& seasons, const std::string& originalTitle,
                               const std::string& preferredQuality,
                               const std::string& magnet, const std::string& releaseTitle,
                               const std::vector<int>& episodes = {});

// Blocking indexer search (call from a worker thread, not the UI thread).
// customQuery: when set, search indexers with that string instead of the auto title/year query.
std::vector<ReleaseHit> searchReleasesInteractive(
    MediaType type, int tmdbId, const std::string& title, const std::string& year,
    const std::string& imdbId, const std::vector<int>& seasons,
    const std::string& originalTitle, const std::string& preferredQuality,
    const std::vector<int>& episodes = {},
    const std::string& customQuery = {});

std::vector<MediaRequest> listRequests();
bool cancelRequest(const std::string& id);
// Clear Available entries whose library files were deleted.
void onLibraryRemoved(const std::string& pathOrFolder);
// Point request at the ZIP after archiving (keeps Available + TMDB for library posters).
void onLibraryArchived(const std::string& videoPath, const std::string& folderPath,
                       const std::string& zipPath);
// Register (or refresh) an Available library entry after importing an export ZIP.
void onLibraryImported(MediaType type, int tmdbId, const std::string& title,
                       const std::string& year, const std::string& imdbId,
                       const std::string& originalTitle, const std::string& libraryPath);
void syncAppStatuses();

} // namespace stack
