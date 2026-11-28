// Victory choice (#142, 11-26): win=13 with a complete '13 victory (EVP and EVZ) -> his own; without one -> no entry, the
// game's generic victory (filing the body donor's made 39 imports celebrate as Brodus Clay / AJ Lee). win=donor -> the
// donor's EVP with its own-number word (Be16 at expanded +32, 6000+donor) retargeted to 6000+target (WWE13SharedRetargetEvp).
#include "../wwe13_convert.h"
#include "../wwe13_shared.h"

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace wwe2k14::launcher;

namespace {

void Check(bool condition, const std::string& message) {
  if (!condition) throw std::runtime_error(message);
}

uint16_t Be16(const std::vector<uint8_t>& bytes, size_t at) {
  return static_cast<uint16_t>((uint16_t(bytes[at]) << 8) | bytes[at + 1]);
}

void PutBe16(std::vector<uint8_t>* bytes, size_t at, uint16_t value) {
  (*bytes)[at] = static_cast<uint8_t>(value >> 8);
  (*bytes)[at + 1] = static_cast<uint8_t>(value);
}

}  // namespace

int main() {
  try {
    // #142 (11-26): no '13 victory -> no entry (generic victory), never the body donor's (Brodus Clay 319 / AJ Lee 298).
    Check(WWE13PickVictory("13", true) == WWE13VictorySource::Own13, "own '13 victory must be used");
    Check(WWE13PickVictory("13", false) == WWE13VictorySource::None, "no '13 victory must not take the body donor's");
    Check(WWE13PickVictory("donor", false) == WWE13VictorySource::Donor, "win=donor keeps the donor's victory");
    constexpr uint32_t kDonorId = 152;
    constexpr uint32_t kTargetId = 400;
    constexpr uint16_t kOldKey = static_cast<uint16_t>(6000 + kDonorId);   // 6152
    constexpr uint16_t kNewKey = static_cast<uint16_t>(6000 + kTargetId);  // 6400

    std::vector<uint8_t> block(40, 0);  // an expanded victory EVP's first block, own number at +32
    PutBe16(&block, 32, kOldKey);

    {  // The fix: the donor fallback retargets 6000+donor to 6000+target and changes nothing else.
      const WWE13ConvertBytes raw = StoreWWE13BpeLiteral(block);
      WWE13ConvertBytes out;
      std::string error;
      Check(WWE13SharedRetargetEvp(raw, kNewKey, kOldKey, &out, &error),
            "retarget with the matching old key must succeed: " + error);
      Check(error.empty(), "a successful retarget must not set an error");
      WWE13ConvertBytes decoded;
      Check(DecodeWWE13Bpe(out, &decoded, &error), "the retargeted EVP must still decode: " + error);
      Check(decoded.size() == block.size(), "the expanded block keeps its size");
      Check(Be16(decoded, 32) == kNewKey, "the own-number field is now 6000+target");
      Check(Be16(decoded, 32) != kOldKey, "the donor's own number is gone");
      for (size_t i = 0; i < decoded.size(); ++i) {
        if (i == 32 || i == 33) continue;
        Check(decoded[i] == block[i], "only the own-number word changes (byte " + std::to_string(i) + ")");
      }
    }
    {  // A wrong old key is refused.
      const WWE13ConvertBytes raw = StoreWWE13BpeLiteral(block);
      WWE13ConvertBytes out;
      std::string error;
      Check(!WWE13SharedRetargetEvp(raw, kNewKey, 9999, &out, &error), "a mismatched old key must be refused");
      Check(!error.empty(), "the mismatch refusal explains itself");
    }
    {  // Bytes that are not a BPE file are refused.
      const WWE13ConvertBytes raw = {'n', 'o', 't', 'b', 'p', 'e'};
      WWE13ConvertBytes out;
      std::string error;
      Check(!WWE13SharedRetargetEvp(raw, kNewKey, kOldKey, &out, &error), "non-BPE input must be refused");
      Check(!error.empty(), "the non-BPE refusal explains itself");
    }
    std::cout << "wwe13_victory_retarget_test: PASS\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "wwe13_victory_retarget_test: FAIL: " << error.what() << "\n";
    return 1;
  }
}
