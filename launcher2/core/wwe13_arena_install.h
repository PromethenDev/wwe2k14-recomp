#pragma once

#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "launcher_core.h"
#include "wwe13_arena.h"

namespace wwe2k14::launcher {

// The WWE '13 arenas WWE 2K14 does not have (G4 report): 5 Capitol Punishment, 10 Vengeance, 15 WrestleMania XXVIII,
// 28-49 the Attitude Era arenas. Each item says whether the player's WWE '13 folder has its file.
struct WWE13ArenaItem {
  uint32_t source_id = 0;
  std::string name;      // the '13 English name (string 40002 + id)
  std::string picture;   // its arena-select picture in the '13 MatchHD MUAS bank
  bool available = false;
  std::string missing_reason;
};
std::vector<WWE13ArenaItem> ListWWE13Arenas(const std::filesystem::path& wwe13_base, std::string* error);

// Proven free target numbers for the 25-arena import. Targets without a stock arena record use the game's guarded record
// relocation path, enabled automatically while the imported arena list exists.
std::vector<uint32_t> FreeWWE13ArenaNumbers(const std::filesystem::path& game_folder);
const std::vector<uint32_t>& WWE13ArenaImportTargets();

// The '13 arena number -> its picture in MatchHD MLYE/MUAS 7001 (from WWE '13's own arena table, update image 0x82040110).
std::string WWE13ArenaPicture(uint32_t source_id);

// The list the game hook reads (WWE2K14_ARENA_LIST): exe_dir/mods/wwe13/arenas.txt.
std::filesystem::path WWE13ArenaListFile(const Paths& paths);

// The imported arenas for the Mods > Arenas list (owner 11-28): arena numbers from arenas.txt ("id tag [ramp]" lines), names
// from the game's pac/string.pac (key 40002 + id, written by the import, so imports from older launchers are named too).
// A number without a name shows as "ARENA <id>".
struct WWE13ImportedArena {
  uint32_t arena = 0;
  std::string name;
};
std::vector<WWE13ImportedArena> ParseWWE13ImportedArenas(const std::string& list_text,
                                                          const std::map<uint32_t, std::string>& names);
std::vector<WWE13ImportedArena> ReadWWE13ImportedArenas(const Paths& paths, const std::filesystem::path& game_folder);

struct WWE13ArenaImportSummary {
  std::vector<std::string> lines;   // "VENGEANCE -> arena 10" ..., plus notes (stage movies not converted ...)
};
// Converts the chosen '13 arenas onto the free numbers in order and applies them in one transaction with its own undo
// set (backups/wwe13-arenas). The '13 folder is read only. bink_converter may be empty: the arenas then get no MOV/MVAB
// stage movies (their Bink 1 MOVT is copied either way).
// target_ids (optional, one per source id): put each arena on that free number instead of the next free one in order.
Result RunWWE13ArenaImport(const Paths& paths, const std::filesystem::path& game_folder,
                           const std::filesystem::path& wwe13_base, const std::vector<uint32_t>& source_ids,
                           const std::filesystem::path& bink_converter, const ProgressFn& progress, CancelFlag& cancel,
                           WWE13ArenaImportSummary* summary, const std::vector<uint32_t>& target_ids = {});

// Remove one imported arena (owner 11-28). The arena import is one undo set, so this takes it off and imports the other
// arenas again onto the same arena numbers. The plan is checked before anything changes: every other arena must be found
// by name in the WWE '13 files.
struct WWE13ArenaKeepPlan {
  std::vector<uint32_t> sources;  // WWE '13 arena numbers to import again
  std::vector<uint32_t> targets;  // the arena number each one had
};
bool PlanWWE13ArenaRemoval(const std::vector<WWE13ImportedArena>& installed, const std::vector<WWE13ArenaItem>& items,
                           uint32_t remove_arena, WWE13ArenaKeepPlan* plan, std::string* error);
Result RemoveOneWWE13Arena(const Paths& paths, const std::filesystem::path& game_folder,
                           const std::filesystem::path& wwe13_base, uint32_t remove_arena,
                           const std::filesystem::path& bink_converter, const ProgressFn& progress, CancelFlag& cancel,
                           std::vector<std::string>* notes = nullptr);  // notes: what the put-back left out (stage movies)

}  // namespace wwe2k14::launcher
