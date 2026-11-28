// Owner 11-28: Mods > Arenas lists the imported arenas. The list comes from arenas.txt (the file the game reads) and the
// names the import wrote into the game's string.pac. Synthetic text only; WWE2K14_ARENA25_FIXTURE (optional) checks a
// real imported game folder.
#ifdef NDEBUG
#undef NDEBUG
#endif

#include "../wwe13_arena_install.h"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace wwe2k14::launcher;

namespace {
void Check(bool condition, const std::string& message) {
  if (!condition) throw std::runtime_error(message);
}
}  // namespace

int main() {
  try {
    const std::map<uint32_t, std::string> names{{10, "SMACKDOWN '99"}, {25, "RAW IS WAR '97"}, {7, "STOCK"}};
    const auto list = ParseWWE13ImportedArenas("10 W13_10 1\n18 W13_18 0\r\n25 W13_25\n\nbad line\n100 W13_X 1\n10 W13_10 1\n7\n5 \r\n", names);
    Check(list.size() == 3, "three arenas, got " + std::to_string(list.size()));
    Check(list[0].arena == 10 && list[0].name == "SMACKDOWN '99", "arena 10 by name");
    Check(list[1].arena == 18 && list[1].name == "ARENA 18", "arena 18 without a name");
    Check(list[2].arena == 25 && list[2].name == "RAW IS WAR '97", "arena 25 by name");
    Check(ParseWWE13ImportedArenas("", names).empty(), "empty list");

    // Remove one arena: the others go back on their own numbers, matched by name in the WWE '13 list.
    std::vector<WWE13ArenaItem> items(3);
    items[0].source_id = 5; items[0].name = "CAPITOL PUNISHMENT"; items[0].available = true;
    items[1].source_id = 31; items[1].name = "RAW IS WAR '97"; items[1].available = true;
    items[2].source_id = 28; items[2].name = "SMACKDOWN '99"; items[2].available = false; items[2].missing_reason = "gone";
    const std::vector<WWE13ImportedArena> installed{{18, "CAPITOL PUNISHMENT"}, {25, "RAW IS WAR '97"}, {10, "SMACKDOWN '99"}};
    WWE13ArenaKeepPlan plan;
    std::string error;
    Check(PlanWWE13ArenaRemoval(installed, items, 10, &plan, &error), "remove 10: " + error);
    Check((plan.sources == std::vector<uint32_t>{5, 31}) && (plan.targets == std::vector<uint32_t>{18, 25}), "remove 10: keep 5->18, 31->25");
    Check(!PlanWWE13ArenaRemoval(installed, items, 18, &plan, &error) && error.find("gone") != std::string::npos,
          "remove 18: SMACKDOWN '99 missing in the WWE '13 files refuses before any change");
    Check(!PlanWWE13ArenaRemoval(installed, items, 19, &plan, &error), "remove 19: not imported");
    const std::vector<WWE13ImportedArena> unnamed{{18, "ARENA 18"}, {25, "RAW IS WAR '97"}};
    Check(!PlanWWE13ArenaRemoval(unnamed, items, 25, &plan, &error), "an arena without its name cannot be put back: refuse");

    if (const char* fixture = std::getenv("WWE2K14_ARENA25_FIXTURE")) {
      Paths paths;
      paths.exe_dir = fixture;
      const auto real = ReadWWE13ImportedArenas(paths, std::filesystem::path(fixture) / "WWE 2K14");
      for (const auto& a : real) std::cout << a.arena << " " << a.name << "\n";
      // What the fixture's import chose (docs/tasks/ARENA25-launch.md).
      const std::vector<std::pair<uint32_t, std::string>> want{{10, "SMACKDOWN '99"}, {18, "CAPITOL PUNISHMENT"},
          {19, "VENGEANCE"}, {20, "WRESTLEMANIA XXVIII"}, {24, "RAW IS WAR '98"}, {25, "RAW IS WAR '97"}};
      Check(real.size() == want.size(), "fixture: six arenas");
      for (size_t i = 0; i < want.size(); ++i)
        Check(real[i].arena == want[i].first && real[i].name == want[i].second, "fixture: arena " + std::to_string(want[i].first));
    }
  } catch (const std::exception& e) {
    std::cerr << "FAIL: " << e.what() << "\n";
    return 1;
  }
  std::cout << "PASS wwe13_imported_arenas_test\n";
  return 0;
}
