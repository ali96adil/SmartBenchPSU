#include "smartbenchpsu/ota_stage.hpp"

#include <cassert>
#include <cstring>
#include <iostream>

using namespace smartbenchpsu::update;
constexpr CandidateFacts good{true,true,true,true,true,true,1,2};
constexpr Digest expected{42};
constexpr std::uint8_t image[]{3,1,4,1,5,9,2,6};
constexpr auto length = sizeof(image);

struct Port final : StagePort {
  std::uint8_t inactive[length]{};
  unsigned attempts{}, abandons{}, selections{};
  std::size_t offset{};
  bool fail_append{}, fail_cleanup{}, fail_select{};
  bool begin_inactive(std::size_t n) override {
    ++attempts;
    return n <= length;
  }
  bool append(const std::uint8_t* data, std::size_t n) override {
    if (fail_append) return false;
    assert(n <= length - offset);
    std::memcpy(inactive + offset, data, n);
    offset += n;
    return true;
  }
  bool verify_inactive(const Digest& digest, std::size_t n, std::uint32_t version) override {
    return digest == expected && n == length && version == 2 &&
           std::memcmp(inactive, image, length) == 0;
  }
  bool select_verified() override { ++selections; return !fail_select; }
  bool abandon_inactive() override { ++abandons; return !fail_cleanup; }
};

int main() {
  for (std::size_t split = 0; split <= length; ++split) {
    Port p;
    {
      Staging interrupted(p);
      assert(interrupted.begin(good, expected, length, 0, 50));
      if (split) assert(interrupted.write(0, image, split, 1, true));
      assert(!p.selections);
    }
    assert(p.abandons == 1 && !p.selections);
    Port q;
    Staging retry(q);
    assert(retry.begin(good, expected, length, 10, 50));
    if (split) assert(retry.write(0, image, split, 11, true));
    if (split < length) assert(retry.write(split, image+split, length-split, 12, true));
    assert(retry.state() == Transfer::Verified && !q.selections);
    assert(retry.select(13, true));
    assert(!retry.select(14, true) && q.selections == 1 && !q.abandons);
  }
  for (int i = 0; i < 12; ++i) {
    Port p;
    Staging s(p);
    assert(!s.begin({}, expected, length, 10, 100) && !p.attempts);
    assert(!s.begin(good, expected, length, UINT64_MAX, 1) && !p.attempts);
    assert(s.begin(good, expected, length, 10, 100));
    assert(s.write(0, image, 2, 11, true));
    if (i == 0) s.poll(110, true);
    if (i == 1) s.poll(10, true);
    if (i == 2) s.poll(12, false);
    if (i == 3) s.write(1, image, 2, 12, true);
    if (i == 4) s.write(2, image, SIZE_MAX, 12, true);
    if (i == 5) s.write(2, nullptr, 1, 12, true);
    if (i == 6) s.select(12, true);
    if (i == 7) { p.fail_cleanup = true; s.cancel(); }
    if (i >= 8) {
      if (i == 8) p.inactive[0] ^= 1;
      if (i == 9) p.fail_append = true;
      s.write(2, image+2, length-2, 12, true);
      if (i == 10) s.select(110, true);
      if (i == 11) s.select(13, false);
    }
    assert(s.state() == (i == 7 ? Transfer::RecoveryRequired : Transfer::Aborted));
    assert(!s.select(14, true) && p.abandons == 1 && !p.selections);
  }
  Port p;
  Staging s(p);
  assert(s.begin(good, expected, length, 0, 50));
  assert(s.write(0, image, length, 1, true));
  p.fail_select = true;
  assert(!s.select(2, true));
  s.cancel();
  assert(s.state() == Transfer::RecoveryRequired && !p.abandons && p.selections == 1);
  std::cout << "OTA inactive staging simulations passed\n";
}
