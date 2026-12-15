#include "smartbenchpsu/signed_update.hpp"
#include <cassert>
#include <cstring>
#include <fstream>
#include <iostream>
#include <vector>
using namespace smartbenchpsu::update;
using Buffer = std::vector<std::uint8_t>;
Buffer read_file(const char* name) {
  std::ifstream input(name, std::ios::binary);
  assert(input);
  return {std::istreambuf_iterator<char>(input), {}};
}
Bytes bytes(const Buffer& v) { return {v.data(), v.size()}; }

struct Reader final : ImageReader {
  Buffer data;
  bool fail{};
  Buffer* reused{};
  std::size_t length() const override { return data.size(); }
  bool read(std::size_t offset, std::uint8_t* buffer, std::size_t count) override {
    assert(count <= 512 && offset + count <= data.size());
    if (fail) return false;
    if (reused) (*reused)[7] = 1;
    std::memcpy(buffer, data.data()+offset, count);
    return true;
  }
};
struct Sink final : StagePort {
  unsigned calls{};
  bool begin_inactive(std::size_t) override { ++calls; return true; }
  bool append(const std::uint8_t*, std::size_t) override { return false; }
  bool verify_inactive(const Digest&, std::size_t, std::uint32_t) override { return false; }
  bool select_verified() override { std::abort(); }
  bool abandon_inactive() override { return true; }
};

int main(int argc, char** argv) {
  assert(argc == 3);
  Reader r;
  r.data = read_file(argv[1]);
  auto h = read_file("dev/header.bin"), sig = read_file("dev/signature.der");
  const auto pub = read_file("pub.der"), other = read_file("other.der");
  Trust t{bytes(pub), "synthetic-board", 4, 0xffffffffU};
  VerifiedImage out{};
  auto check = [&] { return verify_image(t, bytes(h), bytes(sig), r, out); };
  assert(check() == Verification::DevelopmentOnly && !out.length);
  r.reused = &h;
  assert(check() == Verification::DevelopmentOnly && !out.length && h[7] == 1);
  r.reused = nullptr;
  h[7] = 0;
  Sink sink;
  Staging stage(sink);
  assert(!begin_signed(stage,t,bytes(h),bytes(sig),r,true,true,true,0,10));
  assert(!sink.calls);
  h[7] = 1;
  assert(check() == Verification::BadSignature);
  h[7] = 0;
  t.public_key_der = bytes(other);
  assert(check() == Verification::BadSignature);
  t.public_key_der = bytes(pub);
  for (auto& b : h) {
    b ^= 1;
    assert(check() != Verification::DevelopmentOnly && !out.length);
    b ^= 1;
  }
  for (auto& b : sig) {
    b ^= 1;
    assert(check() == Verification::BadSignature);
    b ^= 1;
  }
  r.data.back() ^= 1;
  assert(check() == Verification::BadDigest);
  r.data.back() ^= 1;
  t.board = "other-board";
  assert(check() == Verification::WrongBoard);
  t.board = "synthetic-board";
  t.installed = 5;
  assert(check() == Verification::BadVersion);
  t.installed = 4;
  t.capacity = 0;
  assert(check() == Verification::BadLength);
  t.capacity = 0xffffffffU;
  r.fail = true;
  assert(check() == Verification::ReadFailed);
  r.fail = false;
  if (std::string_view(argv[2]) == "synthetic") {
    h = read_file("fixture.bin");
    sig = read_file("fixture.der");
    assert(check() == Verification::Verified && out.version == 5 && out.length == r.length());
    assert(!begin_signed(stage,t,bytes(h),bytes(sig),r,true,false,true,0,10));
    assert(!sink.calls);
    assert(begin_signed(stage,t,bytes(h),bytes(sig),r,true,true,true,0,10));
    assert(sink.calls == 1);
    r.data.pop_back();
    assert(check() == Verification::BadLength && !out.length && !out.version);
  }
  std::cout << "Signed update checks passed: " << argv[2] << "\n";
}
