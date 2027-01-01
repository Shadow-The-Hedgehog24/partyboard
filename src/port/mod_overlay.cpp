#include "port/mod_overlay.hpp"

#include "iso_validate.hpp"
#include <cassert>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_iostream.h>
#include <aurora/dvd.h>
#include <dolphin/dvd.h>
#include <aurora/lib/logging.hpp>
#include <port/config.hpp>
#include <port/settings.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>

namespace partyboard::mod {

namespace {

aurora::Module ModLog("partyboard::mod");

struct OverlayEntry {
    std::string dvdPath;      // e.g. "/data/wa1.bin"
    std::string hostPathUtf8; // absolute UTF-8 host path
    size_t size = 0;
};

bool g_hasBundledData = false;
std::filesystem::path g_activeModRoot;
std::vector<std::unique_ptr<OverlayEntry>> g_entries;
std::vector<AuroraOverlayFile> g_auroraFiles;

std::string ToLowerAscii(std::string s) {
    for (char& c : s) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return s;
}

bool HasDiscExtension(const std::filesystem::path& p) {
    const std::string ext = ToLowerAscii(p.extension().string());
    return ext == ".rvz" || ext == ".iso" || ext == ".gcm" || ext == ".wia" || ext == ".ciso";
}

void* OverlayOpen(void* userdata) {
    const auto* entry = static_cast<const OverlayEntry*>(userdata);
    if (!entry) {
        return nullptr;
    }
    SDL_IOStream* io = SDL_IOFromFile(entry->hostPathUtf8.c_str(), "rb");
    if (!io) {
        ModLog.error("Failed to open overlay file '{}': {}", entry->hostPathUtf8, SDL_GetError());
    }
    return io;
}

void OverlayClose(void* handle) {
    if (handle) {
        SDL_CloseIO(static_cast<SDL_IOStream*>(handle));
    }
}

int64_t OverlayRead(void* handle, uint8_t* buf, size_t len) {
    if (!handle) {
        return -1;
    }
    if (len == 0) {
        return 0;
    }
    auto* io = static_cast<SDL_IOStream*>(handle);
    const size_t n = SDL_ReadIO(io, buf, len);
    if (n == 0 && SDL_GetIOStatus(io) != SDL_IO_STATUS_EOF) {
        return -1;
    }
    return static_cast<int64_t>(n);
}

int64_t OverlaySeek(void* handle, int64_t offset, int32_t whence) {
    if (!handle) {
        return -1;
    }
    SDL_IOWhence sdlWhence = SDL_IO_SEEK_SET;
    switch (whence) {
        case SEEK_SET: sdlWhence = SDL_IO_SEEK_SET; break;
        case SEEK_CUR: sdlWhence = SDL_IO_SEEK_CUR; break;
        case SEEK_END: sdlWhence = SDL_IO_SEEK_END; break;
        default: return -1;
    }
    return SDL_SeekIO(static_cast<SDL_IOStream*>(handle), offset, sdlWhence);
}

const AuroraOverlayCallbacks kOverlayCallbacks = {
    .open = &OverlayOpen,
    .close = &OverlayClose,
    .read = &OverlayRead,
    .seek = &OverlaySeek,
};

std::vector<std::filesystem::path> CandidateGameDataDirs() {
    std::vector<std::filesystem::path> dirs;

    if (const char* envMod = std::getenv("ULTIMATE_MP4_DATA")) {
        if (*envMod) {
            dirs.emplace_back(envMod);
        }
    }

    // When running from a Linux AppImage, check both next to the .AppImage file
    // and inside the mounted SquashFS payload (SDL_GetBasePath()).
    if (const char* appImage = std::getenv("APPIMAGE")) {
        if (*appImage) {
            std::error_code ec;
            const auto appDir = std::filesystem::path(appImage).parent_path();
            if (!appDir.empty() && std::filesystem::exists(appDir, ec)) {
                dirs.push_back(appDir / "game_data");
                dirs.push_back(appDir / "MP4-Bowser-claude-test");
            }
        }
    }

    if (const char* base = SDL_GetBasePath()) {
        const std::filesystem::path baseDir(base);
        dirs.push_back(baseDir / "game_data");
        dirs.push_back(baseDir.parent_path() / "game_data");
        dirs.push_back(baseDir / "MP4-Bowser-claude-test");
    }

    std::error_code ec;
    const auto cwd = std::filesystem::current_path(ec);
    if (!ec && !cwd.empty()) {
        dirs.push_back(cwd / "game_data");
        dirs.push_back(cwd / "MP4-Bowser-claude-test");
    }

    return dirs;
}

std::filesystem::path FindDiscInDir(const std::filesystem::path& dir) {
    std::error_code ec;
    if (!std::filesystem::is_directory(dir, ec)) {
        return {};
    }

    // Prefer base.rvz / base.iso first
    for (const char* preferred : {"base.rvz", "base.iso", "Mario Party 4 (USA).rvz", "Mario Party 4 (USA).iso"}) {
        const auto cand = dir / preferred;
        if (std::filesystem::is_regular_file(cand, ec)) {
            partyboard::iso::DiscInfo info{};
            const auto u8 = cand.u8string();
            const std::string pathStr(reinterpret_cast<const char*>(u8.data()), u8.size());
            if (partyboard::iso::inspect(pathStr.c_str(), info) == partyboard::iso::ValidationError::Success) {
                return cand;
            }
        }
    }

    for (std::filesystem::directory_iterator it(dir, ec); !ec && it != std::filesystem::directory_iterator(); it.increment(ec)) {
        if (it->is_regular_file(ec) && HasDiscExtension(it->path())) {
            partyboard::iso::DiscInfo info{};
            const auto u8 = it->path().u8string();
            const std::string pathStr(reinterpret_cast<const char*>(u8.data()), u8.size());
            if (partyboard::iso::inspect(pathStr.c_str(), info) == partyboard::iso::ValidationError::Success) {
                return it->path();
            }
        }
    }

    return {};
}

} // namespace

void AutoConfigureBundledData() {
    g_hasBundledData = false;
    g_activeModRoot.clear();

    std::error_code ec;

    // 1. Check user-configured modRootPath setting first, if set
    const std::string configuredMod = partyboard::getSettings().backend.modRootPath.getValue();
    if (!configuredMod.empty()) {
        const std::filesystem::path p(reinterpret_cast<const char8_t*>(configuredMod.c_str()));
        if (std::filesystem::is_directory(p, ec)) {
            g_activeModRoot = p;
        }
    }

    // 2. Scan bundled game_data/ candidates
    for (const auto& cand : CandidateGameDataDirs()) {
        if (!std::filesystem::is_directory(cand, ec)) {
            continue;
        }
        if (g_activeModRoot.empty() && (std::filesystem::is_directory(cand / "files", ec) ||
                                        std::filesystem::is_directory(cand / "data", ec))) {
            g_activeModRoot = cand;
        }
        const auto disc = FindDiscInDir(cand);
        if (!disc.empty()) {
            g_hasBundledData = true;
            if (g_activeModRoot.empty()) {
                g_activeModRoot = cand;
            }
            const auto curIso = partyboard::getSettings().backend.isoPath.getValue();
            partyboard::iso::DiscInfo info{};
            if (curIso.empty() ||
                partyboard::iso::inspect(curIso.c_str(), info) != partyboard::iso::ValidationError::Success) {
                const auto u8 = disc.u8string();
                const std::string discUtf8(reinterpret_cast<const char*>(u8.data()), u8.size());
                ModLog.info("Auto-configured bundled base disc: {}", discUtf8);
                partyboard::getSettings().backend.isoPath.setValue(discUtf8);
                partyboard::getSettings().backend.isoVerification.setValue(partyboard::DiscVerificationState::Success);
                partyboard::getSettings().backend.skipPreLaunchUI.setValue(true);
                partyboard::getSettings().backend.wasPresetChosen.setValue(true);
                partyboard::config::Save();
            }
            break;
        }
    }
}

void ApplyDvdOverlays() {
    g_entries.clear();
    g_auroraFiles.clear();

    if (g_activeModRoot.empty()) {
        return;
    }

    std::error_code ec;
    std::filesystem::path filesRoot = g_activeModRoot / "files";
    if (!std::filesystem::is_directory(filesRoot, ec)) {
        // Also support pointing directly at a files/ folder containing data/, sound/, mess/
        if (std::filesystem::is_directory(g_activeModRoot / "data", ec) ||
            std::filesystem::is_directory(g_activeModRoot / "sound", ec)) {
            filesRoot = g_activeModRoot;
        } else {
            return;
        }
    }

    for (std::filesystem::recursive_directory_iterator it(
             filesRoot, std::filesystem::directory_options::skip_permission_denied, ec);
         !ec && it != std::filesystem::recursive_directory_iterator();
         it.increment(ec)) {
        if (!it->is_regular_file(ec)) {
            continue;
        }

        const auto rel = std::filesystem::relative(it->path(), filesRoot, ec);
        if (ec || rel.empty()) {
            continue;
        }

        std::string relGeneric = rel.generic_string();
        const std::string relLower = ToLowerAscii(relGeneric);

        // Skip PowerPC .rel overlays so native PC shared libraries are used and
        // dolassets.cpp still reads INCLUDE_NINTENDODATA from vanilla bootDll.rel on base.rvz.
        if (relLower.rfind("dll/", 0) == 0 ||
            (relLower.size() >= 4 && relLower.compare(relLower.size() - 4, 4, ".rel") == 0)) {
            continue;
        }

        const uintmax_t fileSize = std::filesystem::file_size(it->path(), ec);
        if (ec || fileSize > 0xFFFFFFFFull) {
            continue;
        }

        auto entry = std::make_unique<OverlayEntry>();
        entry->dvdPath = "/" + relGeneric;
        const auto hostU8 = it->path().u8string();
        entry->hostPathUtf8.assign(reinterpret_cast<const char*>(hostU8.data()), hostU8.size());
        entry->size = static_cast<size_t>(fileSize);

        g_entries.push_back(std::move(entry));
    }

    // Register virtual /dll/<lower_stem>.rel FST entries for installed native PC REL libraries (.so/.dll/.dylib)
    // that are not already present on base.rvz (e.g. w01smjdll, w01mpsdll, w01smpdll, w01mp1dll..w01mp7dll,
    // dcruisedll, mp3dueldll, m100dll..m371dll, m501dll..m791dll, m1001dll..m1010dll).
    // Skipping vanilla overlays already on base.rvz (especially bootdll.rel) preserves dolassets.cpp's
    // INCLUDE_NINTENDODATA read from vanilla bootDll.rel on base.rvz.
    {
        std::vector<std::filesystem::path> relDirs;
        if (const char* base = SDL_GetBasePath()) {
            const std::filesystem::path baseDir(base);
            relDirs.push_back(baseDir);
            relDirs.push_back(baseDir / "dll");
            relDirs.push_back(baseDir.parent_path() / "lib");
        }
        const auto cwd = std::filesystem::current_path(ec);
        if (!ec && !cwd.empty()) {
            relDirs.push_back(cwd);
            relDirs.push_back(cwd / "dll");
        }

        auto hasDvdEntry = [](const std::string& dvdPath) {
            for (const auto& e : g_entries) {
                if (e->dvdPath == dvdPath) {
                    return true;
                }
            }
            return false;
        };

        for (const auto& rdir : relDirs) {
            if (!std::filesystem::is_directory(rdir, ec)) {
                continue;
            }
            for (std::filesystem::directory_iterator dit(rdir, ec); !ec && dit != std::filesystem::directory_iterator(); dit.increment(ec)) {
                if (!dit->is_regular_file(ec)) {
                    continue;
                }
                const std::string ext = ToLowerAscii(dit->path().extension().string());
                if (ext != ".so" && ext != ".dll" && ext != ".dylib") {
                    continue;
                }
                std::string stemLower = ToLowerAscii(dit->path().stem().string());
                if (stemLower.rfind("lib", 0) == 0 && stemLower.size() > 6 &&
                    stemLower.compare(stemLower.size() - 3, 3, "dll") == 0) {
                    stemLower.erase(0, 3);
                }
                // Only register MP4/Ultimate REL module names ending in "dll" (never bootdll, dol, sdl3, etc.)
                if (stemLower.size() <= 3 || stemLower.compare(stemLower.size() - 3, 3, "dll") != 0) {
                    continue;
                }
                if (stemLower == "bootdll") {
                    continue;
                }
                const std::string virtualDvdPath = "/dll/" + stemLower + ".rel";
                if (hasDvdEntry(virtualDvdPath)) {
                    continue;
                }
                // If base.rvz already has this .rel (e.g. vanilla w01dll.rel..m463dll.rel), leave base.rvz's FST entry untouched
                if (DVDConvertPathToEntrynum(virtualDvdPath.c_str()) >= 0) {
                    continue;
                }
                const uintmax_t fsz = std::filesystem::file_size(dit->path(), ec);
                auto entry = std::make_unique<OverlayEntry>();
                entry->dvdPath = virtualDvdPath;
                const auto hostU8 = dit->path().u8string();
                entry->hostPathUtf8.assign(reinterpret_cast<const char*>(hostU8.data()), hostU8.size());
                entry->size = (!ec && fsz <= 0xFFFFFFFFull) ? static_cast<size_t>(fsz) : 64;
                g_entries.push_back(std::move(entry));
            }
        }
    }

    if (g_entries.empty()) {
        return;
    }

    std::sort(g_entries.begin(), g_entries.end(),
              [](const std::unique_ptr<OverlayEntry>& a, const std::unique_ptr<OverlayEntry>& b) {
                  return a->dvdPath < b->dvdPath;
              });

    g_auroraFiles.reserve(g_entries.size());
    for (const auto& e : g_entries) {
        g_auroraFiles.push_back(AuroraOverlayFile{
            .fileName = e->dvdPath.c_str(),
            .userData = e.get(),
            .size = e->size,
        });
    }

    aurora_dvd_overlay_callbacks(&kOverlayCallbacks);
    aurora_dvd_overlay_files(g_auroraFiles.data(), g_auroraFiles.size(), nullptr);
    ModLog.info("Mounted {} Ultimate Mario Party 4 DVD overlay files from '{}'",
                g_auroraFiles.size(), filesRoot.string());
}

bool HasBundledGameData() {
    return g_hasBundledData;
}

const std::filesystem::path& GetActiveModRoot() {
    return g_activeModRoot;
}

} // namespace partyboard::mod
