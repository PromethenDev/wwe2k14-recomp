// 2K15 move import: a move gets ITS OWN timed events (leaf 4 -> 5) and words (leaf 6 -> 7), in the row order the game's loader uses,
// and the moves already in the table keep theirs.
#include "../wwe15_moves.h"

#include <iostream>
#include <stdexcept>

using namespace wwe2k14::launcher;
using Bytes = WWE15Bytes;
namespace {
void Check(bool ok, const char* what) { if (!ok) throw std::runtime_error(what); }
void Be(Bytes* b, uint32_t v, int n) { for (int i = n - 1; i >= 0; --i) b->push_back(uint8_t(v >> (8 * i))); }
void Le(Bytes* b, uint32_t v, int n) { for (int i = 0; i < n; ++i) b->push_back(uint8_t(v >> (8 * i))); }
struct Move { uint16_t id; uint32_t start; std::vector<uint32_t> events; std::vector<uint32_t> words; };
using Put = void (*)(Bytes*, uint32_t, int);
void Tables(const std::vector<Move>& moves, Put put, uint32_t shift, std::vector<WWE13PachLeafData>* out) {
  Bytes l0, l1, l2, l4, l5, l6, l7;
  for (const Move& m : moves) {
    put(&l0, m.id, 2); l0.resize(l0.size() + 38, 0);
    put(&l1, m.id, 2); l1.resize(l1.size() + 26, 0);
    put(&l2, m.id, 2); l2.resize(l2.size() + 18, 0);
    put(&l4, m.id, 2); put(&l4, 0, 2); put(&l4, m.start, 4); put(&l4, uint32_t(m.events.size()), 2); put(&l4, 0, 2);
    for (uint32_t e : m.events) put(&l5, e, 4);
    put(&l6, m.id, 2); put(&l6, 0, 2); l6.push_back(uint8_t(m.words.size())); l6.resize(l6.size() + 27, 0);
    for (uint32_t w : m.words) put(&l7, w, 4);
  }
  const std::vector<std::pair<uint32_t, Bytes>> all{{0, l0}, {1, l1}, {2, l2}, {4, l4}, {5, l5}, {6, l6}, {7, l7}};
  for (const auto& [k, b] : all) out->push_back({k + shift, StoreWWE13BpeLiteral(b)});
}
Bytes Rti(const std::vector<uint16_t>& ids) {
  Bytes b{'R', 'T', 'I', 0};
  Le(&b, uint32_t(ids.size()), 4);
  for (uint16_t id : ids) { Le(&b, id, 2); b.resize(b.size() + 30, uint8_t(id)); }
  return b;
}
Bytes Pac(const char* name, const std::vector<Move>& moves, const std::vector<uint16_t>& prompts) {
  std::vector<WWE13PachLeafData> inner;
  Tables(moves, Be, 0, &inner);
  Tables(moves, Le, 10, &inner);
  Bytes in, out, pac;
  std::string error;
  Check(BuildWWE13PachLeaves(inner, &in, false, &error), "inner");
  Check(BuildWWE13PachLeaves({{0, in}, {8, Rti(prompts)}}, &out, true, &error), "outer");
  std::vector<WWE13PacGroupData> groups(1);
  groups[0].name = "MDAT";
  std::string padded = name;
  padded.resize(4, ' ');
  groups[0].entries = {{padded, out}};
  Check(BuildWWE13PacGroups(groups, &pac, &error), error.c_str());
  return pac;
}
std::map<uint32_t, Bytes> Parts(const Bytes& pac, Bytes* prompts) {
  std::vector<WWE13PacGroupData> groups;
  std::vector<WWE13PachLeafData> outer, inner;
  std::string error;
  Check(ReadWWE13PacGroups(pac, &groups, &error) && ReadWWE13PachLeaves(groups[0].entries[0].data, &outer, &error), "outer read");
  std::map<uint32_t, Bytes> t;
  for (auto& l : outer) if (l.id == 8) *prompts = l.data;
  for (auto& l : outer)
    if (l.id == 0) {
      Check(ReadWWE13PachLeaves(l.data, &inner, &error), "inner read");
      for (auto& x : inner) Check(DecodeWWE13Bpe(x.data, &t[x.id], &error), "bpe");
    }
  return t;
}
uint32_t B(const Bytes& b, size_t at, int n) { uint32_t v = 0; for (int i = 0; i < n; ++i) v = v << 8 | b[at + i]; return v; }
// The game's loader: leaf 4 rebased, leaf 6 consumed in order.
std::map<uint16_t, std::pair<std::vector<uint32_t>, std::vector<uint32_t>>> Load(const std::map<uint32_t, Bytes>& t) {
  std::map<uint16_t, std::pair<std::vector<uint32_t>, std::vector<uint32_t>>> r;
  uint32_t base = 0, end = 0, word = 0;
  for (size_t o = 0; o < t.at(4).size(); o += 12) {
    uint32_t start = B(t.at(4), o + 4, 4);
    const uint32_t n = B(t.at(4), o + 8, 2);
    if (start == 0 && o) base = end;
    start += base; end = start + n;
    Check(end * 4 <= t.at(5).size(), "events inside the table");
    for (uint32_t k = start; k < end; ++k) r[uint16_t(B(t.at(4), o, 2))].first.push_back(B(t.at(5), k * 4, 4));
  }
  for (size_t o = 0; o < t.at(6).size(); o += 32)
    for (uint32_t n = t.at(6)[o + 4]; n--; ++word) r[uint16_t(B(t.at(6), o, 2))].second.push_back(B(t.at(7), word * 4, 4));
  Check(word * 4 == t.at(7).size(), "every word used");
  return r;
}
}  // namespace

int main() {
  try {
    std::string error;
    // 2K14: two blocks of moves. 2K15: block starts at 400 and 506 (start 0), as in the game's files.
    const Bytes m14 = Pac("PRM6", {{450, 0, {1, 2}, {91}}, {700, 0, {3}, {}}, {701, 1, {4, 5}, {92, 93}}}, {450, 701});
    const Bytes m15 = Pac("PRM", {{400, 0, {10, 11, 12}, {81}}, {401, 3, {13}, {}}, {506, 0, {20, 21}, {82, 83}}, {507, 2, {22, 23, 24}, {84}}, {508, 5, {25}, {85}}},
                          {400, 507});
    Bytes out, prompts;
    WWE15PrmReport report;
    Check(ExtendWWE15Prm6(m14, m15, {401, 507}, &out, &report, &error), error.c_str());
    const auto t = Parts(out, &prompts);
    const auto moves = Load(t);
    using V = std::vector<uint32_t>;
    Check(moves.size() == 5, "five moves");
    Check(moves.at(507).first == V({22, 23, 24}) && moves.at(507).second == V({84}), "507 has its own events and words");
    Check(moves.at(401).first == V({13}) && moves.at(401).second.empty(), "401 has its own events");
    Check(moves.at(450).first == V({1, 2}) && moves.at(450).second == V({91}), "450 unchanged");
    Check(moves.at(700).first == V({3}) && moves.at(701).first == V({4, 5}) && moves.at(701).second == V({92, 93}), "700, 701 unchanged");
    for (uint32_t leaf : {5u, 7u})
      for (size_t o = 0; o < t.at(leaf).size(); o += 4)
        Check(t.at(leaf)[o] == t.at(leaf + 10)[o + 3] && t.at(leaf)[o + 3] == t.at(leaf + 10)[o], "mirror matches");
    for (size_t o = 0; o < t.at(4).size(); o += 12)
      for (int i = 0; i < 4; ++i) Check(t.at(4)[o + 4 + i] == t.at(14)[o + 7 - i], "start mirror matches");
    Check(prompts.size() == 8 + 3 * 32 && prompts[4] == 3 && prompts[8] == uint8_t(450 & 255) && prompts[40] == uint8_t(507 & 255) &&
          prompts[72] == uint8_t(701 & 255), "prompt rows: 450, 507, 701");
    Check(report.rows_added[2] == 2 && report.rows_added[5] == 4 && report.rows_added[7] == 1 && report.rows_added[8] == 1, "report");
    std::cout << "ALL PASS\n";
    return 0;
  } catch (const std::exception& e) {
    std::cerr << "FAIL " << e.what() << '\n';
    return 1;
  }
}
