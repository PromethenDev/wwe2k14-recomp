// Owner 11-27 Mods page: Remove on the WWE '13 wrestlers box takes off what sits on top of them first (the WWE '13
// arenas, then the WWE 2K15 wrestlers), then the WWE '13 wrestlers. Before, the player met "Undo the WWE 2K15 import
// first" (laptop log 11-26). Synthetic files only, no game data.
#ifdef NDEBUG
#undef NDEBUG
#endif

#include "../wwe13_install.h"
#include "../wwe15_install.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;
using namespace wwe2k14::launcher;

namespace {

void Check(bool condition, const std::string& message) {
  if (!condition) throw std::runtime_error(message);
}

void Write(const fs::path& path, const std::string& text) {
  fs::create_directories(path.parent_path());
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  out << text;
  if (!out) throw std::runtime_error("cannot write " + path.string());
}

std::string Read(const fs::path& path) {
  std::ifstream in(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

struct Fixture {
  fs::path root, game;
  Paths paths;
};

Fixture Make(const std::string& name) {
  Fixture f;
#ifdef WWE2K14_LAUNCHER_TESTDATA
  f.root = fs::path(WWE2K14_LAUNCHER_TESTDATA) / name;
#else
  f.root = fs::temp_directory_path() / name;
#endif
  std::error_code ignored;
  fs::remove_all(f.root, ignored);
  f.game = f.root / "game";
  f.paths.exe_dir = f.root / "launcher";
  f.paths.game_exe = f.game / "wwe2k14";
  f.paths.userdata_dir = f.paths.exe_dir / "userdata";
  f.paths.backups_dir = f.paths.exe_dir / "backups";
  fs::create_directories(f.paths.userdata_dir);
  Write(f.game / "pac" / "ch" / "ch152.pac", "stock ch152");
  Write(f.game / "pac" / "string.pac", "stock strings");
  Write(f.paths.exe_dir / "own-slots.txt", "# player-owned slots\n200\n");
  return f;
}

// The three layers in the order a player installs them: WWE '13 wrestlers, WWE 2K15 wrestlers, WWE '13 arenas.
void InstallAll(Fixture& f, bool with15, bool with_arenas) {
  CancelFlag cancel{false};
  const fs::path stage13 = f.root / "stage13" / "files";
  Write(stage13 / "game" / "pac" / "ch" / "ch152.pac", "wwe13 ch152");
  Write(stage13 / "launcher" / "own-slots.txt", "# player-owned slots\n152\n200\n");
  Write(stage13 / "launcher" / "mods" / "wwe13" / "roster.tsv", "#game WWE '13\n152\tShane McMahon\tM\n");
  Result r = ApplyWWE13StagedFiles(f.paths, f.game, stage13, {}, cancel, nullptr);
  Check(r.ok, "WWE '13 apply: " + r.error);
  if (with15) {
    const fs::path stage15 = f.root / "stage15" / "files";
    Write(stage15 / "game" / "pac" / "ch" / "ch153.pac", "wwe15 ch153");
    Write(stage15 / "launcher" / "mods" / "wwe15" / "import.txt", "source=test\n");
    r = ApplyWWE15StagedFiles(f.paths, f.game, stage15, {}, cancel);
    Check(r.ok, "WWE 2K15 apply: " + r.error);
    Check(HasWWE15Import(f.paths), "WWE 2K15 import recorded");
  }
  if (with_arenas) {
    const fs::path stage_a = f.root / "stage-arenas";
    Write(stage_a / "game" / "pac" / "string.pac", "arena strings");
    Write(stage_a / "game" / "pac" / "bg" / "bg10.pac", "new arena");
    Write(stage_a / "launcher" / "mods" / "wwe13" / "arenas.txt", "10 W13_10\n");
    r = ApplyWWE13ArenaStagedFiles(f.paths, f.game, stage_a, {}, cancel);
    Check(r.ok, "arena apply: " + r.error);
    Check(HasWWE13ArenaImport(f.paths), "arena import recorded");
  }
}

void ExpectStock(const Fixture& f) {
  Check(!HasWWE13Import(f.paths) && !HasWWE15Import(f.paths) && !HasWWE13ArenaImport(f.paths), "an undo record is left");
  Check(Read(f.game / "pac" / "ch" / "ch152.pac") == "stock ch152", "ch152 not restored");
  Check(Read(f.game / "pac" / "string.pac") == "stock strings", "string.pac not restored");
  Check(!fs::exists(f.game / "pac" / "ch" / "ch153.pac"), "the WWE 2K15 file is left");
  Check(!fs::exists(f.game / "pac" / "bg" / "bg10.pac"), "the arena file is left");
}

void TestAllThreeLayers() {
  Fixture f = Make("mods-remove-layers-all");
  InstallAll(f, true, true);
  CancelFlag cancel{false};
  // What the old Undo wrestlers button did: refused.
  Check(!UndoWWE13Import(f.paths, f.game, {}, cancel).ok, "the plain WWE '13 undo should still refuse with layers on top");
  const Result r = RemoveWWE13ImportWithLayers(f.paths, f.game, {}, cancel);
  Check(r.ok, "remove with layers: " + r.error);
  ExpectStock(f);
}

void TestOnlyWWE13() {
  Fixture f = Make("mods-remove-layers-13");
  InstallAll(f, false, false);
  CancelFlag cancel{false};
  const Result r = RemoveWWE13ImportWithLayers(f.paths, f.game, {}, cancel);
  Check(r.ok, "remove WWE '13 only: " + r.error);
  ExpectStock(f);
}

void TestArenasOnTop() {
  Fixture f = Make("mods-remove-layers-arenas");
  InstallAll(f, false, true);
  CancelFlag cancel{false};
  const Result r = RemoveWWE13ImportWithLayers(f.paths, f.game, {}, cancel);
  Check(r.ok, "remove WWE '13 + arenas: " + r.error);
  ExpectStock(f);
}

// Review 11-27: Remove on the WWE 2K15 card with arenas on top used to fail ("arenas first").
void TestWWE15UnderArenas() {
  Fixture f = Make("mods-remove-layers-15");
  InstallAll(f, true, true);
  CancelFlag cancel{false};
  Check(!UndoWWE15Import(f.paths, f.game, {}, cancel).ok, "the plain WWE 2K15 undo should refuse under arenas");
  const Result r = RemoveWWE15ImportWithLayers(f.paths, f.game, {}, cancel);
  Check(r.ok, "remove 2K15 with layers: " + r.error);
  Check(!HasWWE15Import(f.paths) && !HasWWE13ArenaImport(f.paths), "2K15 or arenas left");
  Check(HasWWE13Import(f.paths), "the WWE '13 wrestlers must stay");
  Check(Read(f.game / "pac" / "ch" / "ch152.pac") == "wwe13 ch152", "WWE '13 file changed");
  Check(Read(f.game / "pac" / "string.pac") == "stock strings", "arena change left");
  Check(!fs::exists(f.game / "pac" / "ch" / "ch153.pac"), "the WWE 2K15 file is left");
}

}  // namespace

int main() {
  try {
    TestAllThreeLayers();
    TestOnlyWWE13();
    TestArenasOnTop();
    TestWWE15UnderArenas();
  } catch (const std::exception& e) {
    std::cerr << "mods_remove_layers_test FAILED: " << e.what() << "\n";
    return 1;
  }
  std::cout << "mods_remove_layers_test passed\n";
  return 0;
}
