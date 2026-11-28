// GitHub #151 / #155: team members without their own WWE 2K15 film take a team film named in the recipe
// (titantron=NAME -> movies/titantron/NAME_0_0.bk2). The names were off by one: tag_0007 is The Shield and tag_0008 is
// D-Generation X (frames checked 11-26: tag_0007 shows "SHIELD", tag_0008 army footage), and there is no Wyatt Family
// team film (tag_0001 Usos, 0002 Funkadactyls, 0003 Bellas, 0004 Goldust/Cody, 0005 Evolution, 0006 RybAxel).
// So Seth/Dean/Roman '15 showed the DX film and Rowan/Harper the Shield film. This test pins the shipped recipe to the
// checked films and checks the name parser the disc copy-out uses.
#include "../wwe15_install.h"
#include "../wwe15_pipeline.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

using namespace wwe2k14::launcher;

namespace {
void Check(bool condition, const std::string& message) {
  if (!condition) throw std::runtime_error(message);
}
std::string FilmOf(const WWE15ImportPort& p) {
  const std::vector<std::string> names = WWE15RecipeFilmNames(p.options);
  return names.empty() ? "" : names.front();
}
}  // namespace

int main() {
  try {
    const std::filesystem::path recipe =
        std::filesystem::path(WWE2K14_WWE13_RECIPE).parent_path() / "wwe2k15-ports.tsv";
    std::vector<WWE15ImportPort> ports;
    std::string error;
    Check(ReadWWE15ImportRecipes(recipe, &ports, &error), "recipe read failed: " + error);
    std::map<uint32_t, std::string> film;
    for (const WWE15ImportPort& p : ports) film[p.source_id] = FilmOf(p);
    // The Shield (2K15 367 Ambrose, 368 Reigns, 369 Rollins): tag_0007.
    for (uint32_t id : {367u, 368u, 369u}) Check(film[id] == "tag_0007", "Shield member " + std::to_string(id) + " has film '" + film[id] + "'");
    // Wyatt Family (400 Rowan, 401 Harper): Bray Wyatt's own film ent_0398 (no team film exists).
    for (uint32_t id : {400u, 401u}) Check(film[id] == "ent_0398", "Wyatt Family member " + std::to_string(id) + " has film '" + film[id] + "'");
    // Usos and Funkadactyls keep their checked team films.
    for (uint32_t id : {332u, 333u}) Check(film[id] == "tag_0001", "Uso " + std::to_string(id) + " has film '" + film[id] + "'");
    for (uint32_t id : {354u, 355u}) Check(film[id] == "tag_0002", "Funkadactyl " + std::to_string(id) + " has film '" + film[id] + "'");
    // Nobody is given D-Generation X's film.
    for (const auto& [id, name] : film) Check(name != "tag_0008", "2K15 " + std::to_string(id) + " is given the D-Generation X film");
    // #151: no import lands on a stock Create-a-Superstar wrestler (159 Piper, 372-375 Punk/HBK/Heyman), whose stock body
    // the game shows instead of the import's model; Seth Rollins '15 moved to the clean slot 438.
    for (const WWE15ImportPort& p : ports)
      Check(!IsWWE2K14StockCasSlot(p.target_id), p.name + " targets stock CAS slot " + std::to_string(p.target_id));
    for (const WWE15ImportPort& p : ports)
      if (p.source_id == 369) Check(p.target_id == 438, "Seth Rollins '15 should be in slot 438");
    {
      const auto bad = std::filesystem::temp_directory_path() / "wwe15-recipe-cas-slot.tsv";
      { std::ofstream(bad) << "369\t159\tSETH ROLLINS '15\t\t369\tnew\t\t3\tgate-one\tM\n"; }
      std::vector<WWE15ImportPort> none;
      std::string why;
      Check(!ReadWWE15ImportRecipes(bad, &none, &why) && why.find("slot 159") != std::string::npos,
            "a recipe row in slot 159 must be refused, got: " + why);
      std::filesystem::remove(bad);
    }
    // #151 review: an old import listing ids the recipe no longer has re-imports without them
    // (with a note) instead of failing after Undo; Seth '15 (369) stays.
    {
      std::vector<uint32_t> ids{369, 998, 400, 999};
      const std::vector<std::string> notes = DropRetiredWWE15Ids(ports, &ids);
      Check(ids == std::vector<uint32_t>{369, 400}, "retired ids not dropped / kept ids changed");
      Check(notes.size() == 2 && notes[0].find("WWE 2K15 wrestler 998") == 0, "retired ids need one named note each");
    }
    // Titus '15 and Darren Young '15 moved off HBK's stock CAS slots 373/375 to 217/216 (only a DSC/M marker there, like
    // the working WWE '13 slots 212 and 316; gate 0, own idslot).
    {
      std::map<uint32_t, uint32_t> slot;
      for (const WWE15ImportPort& p : ports) slot[p.source_id] = p.target_id;
      Check(slot[370] == 216 && slot[371] == 217, "Darren Young '15 / Titus '15 should be in 216 / 217");
    }
    // Parser: only well-formed names.
    Check(WWE15RecipeFilmNames({"titantron=ent_0398", "gate-one"}) == std::vector<std::string>{"ent_0398"}, "parser misses ent_0398");
    Check(WWE15RecipeFilmNames({"titantron=../x"}).empty() && WWE15RecipeFilmNames({"titantron="}).empty(), "parser takes a bad name");
  } catch (const std::exception& e) {
    std::cerr << "FAIL: " << e.what() << "\n";
    return 1;
  }
  std::cout << "wwe15_recipe_films_test: PASS\n";
  return 0;
}
