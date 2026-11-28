// GitHub #202 (+ review): 2K15 imports made by launchers up to 1.7.3 candidate 2 (record version=3) copied every ported move's events
// from the wrong place. The move fix only reaches a player through a new import, so such a record must count as outdated:
// the Mods page then offers "Update wrestlers" (WWE15ImportOutdated = record.version < kWWE15ImportVersion).
#include "../wwe15_install.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <chrono>

using namespace wwe2k14::launcher;
namespace fs = std::filesystem;

namespace {
void Check(bool condition, const std::string& message) {
  if (!condition) throw std::runtime_error(message);
}
}  // namespace

int main() {
  const fs::path dir = fs::temp_directory_path() / ("wwe15-import-version-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
  try {
    fs::create_directories(dir / "mods" / "wwe15");
    std::ofstream(dir / "mods" / "wwe15" / "import.txt", std::ios::binary) << "source=/x/WWE 2K15\nversion=3\nlooks=0\nids=409,410\n";
    Paths paths;
    paths.exe_dir = dir;
    WWE15ImportRecord record;
    Check(ReadWWE15ImportRecord(paths, &record), "record read");
    Check(record.version == 3, "record version read as " + std::to_string(record.version));
    Check(record.version < kWWE15ImportVersion, "a 1.7.x import (version 3) must be offered 'Update wrestlers' for the move fix");
    // #151 #155: a version-4 import (1.7.3 candidate 3) still has the wrong team films, so it is outdated too.
    std::ofstream(dir / "mods" / "wwe15" / "import.txt", std::ios::binary | std::ios::trunc) << "source=/x/WWE 2K15\nversion=4\nlooks=0\nids=369,400\n";
    WWE15ImportRecord record4;
    Check(ReadWWE15ImportRecord(paths, &record4) && record4.version == 4, "version-4 record read");
    Check(record4.version < kWWE15ImportVersion, "a version-4 import (wrong team films) must be offered 'Update wrestlers'");
    // The update runs the import's own pre-checks before it takes the old import out: a too-long folder stops it.
    Paths deep;
    deep.exe_dir = dir / std::string(130, 'x');
    WWE15ImportScan scan;
    const Result room = CheckWWE15ImportRoom(deep, scan, 2, WWE15ImportOptions{});
    Check(!room.ok && room.error.find("Nothing has been changed") != std::string::npos, "long folder path must stop the update");
  } catch (const std::exception& e) {
    std::cerr << "FAIL: " << e.what() << "\n";
    fs::remove_all(dir);
    return 1;
  }
  fs::remove_all(dir);
  std::cout << "PASS\n";
  return 0;
}
