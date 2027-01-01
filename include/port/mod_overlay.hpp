#pragma once

#include <filesystem>
#include <string>

namespace partyboard::mod {

// Scans for a bundled game_data/ directory next to the executable (or AppImage)
// or a user-configured modRootPath. If bundled game_data/ contains a base disc
// image (.rvz/.iso/.gcm), automatically configures isoPath and enables zero-setup launch.
void AutoConfigureBundledData();

// Registers overlaid files from bundled game_data/files/ (or configured modRootPath/files/)
// onto the open Aurora DVD filesystem. Must be called immediately after aurora_dvd_open().
void ApplyDvdOverlays();

// Returns true if bundled game_data/ was detected.
bool HasBundledGameData();

// Returns the active mod root directory (if any).
const std::filesystem::path& GetActiveModRoot();

} // namespace partyboard::mod
