#ifdef NDEBUG
#undef NDEBUG
#endif

#include "launcher_core.h"

#include <cassert>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace wwe2k14::launcher;

namespace {

void PutBe32(std::vector<uint8_t>& data, size_t offset, uint32_t value) {
  data[offset] = static_cast<uint8_t>(value >> 24);
  data[offset + 1] = static_cast<uint8_t>(value >> 16);
  data[offset + 2] = static_cast<uint8_t>(value >> 8);
  data[offset + 3] = static_cast<uint8_t>(value);
}

std::vector<uint8_t> MakeXex() {
  std::vector<uint8_t> data(0x1000, 0);
  PutBe32(data, 0, 0x58455832);      // magic
  PutBe32(data, 8, 0x1000);          // header size
  PutBe32(data, 0x14, 1);            // optional header count
  PutBe32(data, 0x18, 0x00040006);   // execution info key
  PutBe32(data, 0x1C, 0x200);        // offset
  PutBe32(data, 0x204, 0x00000002);  // version
  PutBe32(data, 0x208, 0x00000002);  // base version
  PutBe32(data, 0x20C, 0x545408B2);  // title id
  return data;
}

std::vector<uint8_t> MakeXexp() {
  std::vector<uint8_t> data(0x1000, 0);
  PutBe32(data, 0, 0x58455832);      // magic
  PutBe32(data, 8, 0x1000);          // header size
  PutBe32(data, 0x14, 1);            // optional header count
  PutBe32(data, 0x18, 0x000005FF);   // delta patch descriptor key
  PutBe32(data, 0x1C, 0x200);        // offset
  PutBe32(data, 0x200, 0x4C);        // descriptor size
  PutBe32(data, 0x204, 0x00000102);  // target version
  PutBe32(data, 0x208, 0x00000002);  // source version
  return data;
}

void WriteFile(const fs::path& path, const std::vector<uint8_t>& bytes) {
  fs::create_directories(path.parent_path());
  std::ofstream output(path, std::ios::binary | std::ios::trunc);
  output.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  output.flush();
  assert(output.good());
}

const char* kMissingLine = "Title update data: m3_patch.pac is missing. Install the title update again.";

void CheckCase(const char* name, const fs::path& folder, const Paths& paths, bool expect_missing,
               bool expect_ready) {
  GameFilesStatus status = CheckGameFolder(folder, paths);
  assert(status.update_data_missing == expect_missing);
  const bool line_present = status.detail.find(kMissingLine) != std::string::npos;
  assert(line_present == expect_missing);
  if (expect_ready) assert(status.ready());
  std::cout << "PASS " << name << "\n";
}

}  // namespace

int main() {
  const fs::path root = fs::path(WWE2K14_LAUNCHER_TESTDATA) / "game-files-data";
  std::error_code remove_error;
  fs::remove_all(root, remove_error);
  fs::create_directories(root);

  Paths paths;
  paths.exe_dir = root / "launcher";
  paths.game_exe = paths.exe_dir / "wwe2k14";
  paths.settings_file = paths.exe_dir / "wwe2k14-enhanced.ini";
  paths.userdata_dir = paths.exe_dir / "userdata";
  paths.music_dir = paths.exe_dir / "music";
  paths.logs_dir = paths.exe_dir / "logs";
  paths.backups_dir = paths.exe_dir / "backups";
  paths.default_game_folder = paths.exe_dir / "WWE 2K14";
  fs::create_directories(paths.exe_dir);

  const std::vector<uint8_t> xex = MakeXex();
  const std::vector<uint8_t> xexp = MakeXexp();

  // a. TU found, no pac/m3_patch.pac at all -> warning, still ready.
  {
    const fs::path folder = root / "case-a";
    WriteFile(folder / "default.xex", xex);
    WriteFile(folder / "default.xexp", xexp);
    CheckCase("missing patch file is flagged", folder, paths, true, true);
  }

  // b. TU found, regular file at pac/m3_patch.pac -> no warning.
  {
    const fs::path folder = root / "case-b";
    WriteFile(folder / "default.xex", xex);
    WriteFile(folder / "default.xexp", xexp);
    WriteFile(folder / "pac" / "m3_patch.pac", {0x01, 0x02, 0x03});
    CheckCase("regular patch file is not flagged", folder, paths, false, true);
  }

  // c. TU found, PAC/M3_PATCH.PAC (different case for both components) -> no warning.
  {
    const fs::path folder = root / "case-c";
    WriteFile(folder / "default.xex", xex);
    WriteFile(folder / "default.xexp", xexp);
    WriteFile(folder / "PAC" / "M3_PATCH.PAC", {0x01, 0x02, 0x03});
    CheckCase("case-insensitive patch lookup", folder, paths, false, true);
  }

  // d. TU found, pac/m3_patch.pac is a directory -> warning (only a regular file counts).
  {
    const fs::path folder = root / "case-d";
    WriteFile(folder / "default.xex", xex);
    WriteFile(folder / "default.xexp", xexp);
    fs::create_directories(folder / "pac" / "m3_patch.pac");
    CheckCase("directory named like the patch is flagged", folder, paths, true, true);
  }

  // e. Title update missing (no default.xexp, no patch) -> no warning.
  {
    const fs::path folder = root / "case-e";
    WriteFile(folder / "default.xex", xex);
    CheckCase("missing title update stays quiet", folder, paths, false, false);
  }

  std::cout << "PASS game_files_data_test: 5 cases\n";
  return 0;
}
