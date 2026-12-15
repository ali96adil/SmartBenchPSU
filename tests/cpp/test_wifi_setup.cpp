#include "smartbenchpsu/wifi_setup.hpp"

#include <cassert>
#include <cstring>
#include <iostream>

using namespace smartbenchpsu;
using namespace smartbenchpsu::wifi;
using provisioning::Transport;
constexpr auto ble = Transport::Ble;
constexpr auto ap = Transport::SetupAccessPoint;

Conditions facts(std::uint64_t now) { return {{true, true}, true, true, now}; }

Profile profile(unsigned char name) {
  Profile p{1, 1, 1, 16, name};
  std::memset(&p[36], name, 16);
  return p;
}

struct FakePort final : TrialPort {
  Profile saved = profile('A'), trial{};
  unsigned starts{}, commits{}, restores{};
  std::uint64_t current{};
  bool start_ok{true}, save_ok{true}, restore_ok{true};
  bool try_station(std::uint64_t id, const Profile& p) override {
    ++starts;
    current = id;
    trial = p;
    return start_ok;
  }
  bool commit_verified(std::uint64_t id) override {
    assert(id == current);
    ++commits;
    if (!save_ok) return false;
    saved = trial;
    trial = {};
    return true;
  }
  bool discard_and_restore(std::uint64_t id) override {
    assert(id == current);
    ++restores;
    trial = {};
    return restore_ok;
  }
};

struct Fixture {
  FakePort port;
  network::NetworkOwner owner;
  Setup setup{owner, port};
  std::uint64_t id{};
  Profile next{profile('B')};
  Fixture() { owner.start(false, {true, true}, 0); }
  void open(Transport transport = ble, std::uint64_t now = 1) {
    assert(setup.begin(transport, true, facts(now), 30000));
    id = owner.status().generation;
    assert(!setup.begin(transport, true, facts(now), 30000));
  }
  bool send() { return setup.receive(id, ble, 0, next.data(), next.size(), facts(2)); }
};

int main() {
  for (auto transport : {ble, ap}) {
    for (std::size_t cut = 1; cut < 100; ++cut) {
      Fixture f;
      f.open(transport);
      assert(f.setup.receive(f.id, transport, 0, f.next.data(), cut, facts(2)));
      assert(!f.port.starts && !f.setup.connected(f.id, true, facts(3)));
      assert(f.setup.receive(f.id, transport, cut, f.next.data()+cut, 100-cut, facts(4)));
      assert(f.port.trial == f.next && f.port.saved == profile('A'));
      assert(!f.setup.connected(f.id+1, true, facts(5)));
      assert(f.setup.connected(f.id, true, facts(6)));
      assert(f.owner.status().phase == network::Phase::Online);
      assert(!f.setup.connected(f.id, true, facts(7)));
      assert(f.port.saved == f.next && f.port.commits == 1 && !f.port.restores);
    }
  }
  for (int reason = 0; reason < 10; ++reason) {
    Fixture f;
    f.open();
    if (reason == 0) f.port.start_ok = false;
    assert(f.send() == (reason != 0));
    auto c = facts(3);
    bool verified = true;
    switch (reason) {
      case 1: verified = false; break;
      case 2: c.authenticated = false; break;
      case 3: c.off_confirmed = false; break;
      case 4: c.security.encrypted_store = false; break;
      case 5: c.now_ms = 15002; break;
      case 6: c.now_ms = 1; break;
      case 7: f.port.save_ok = false; break;
      case 8: f.setup.cancel(); break;
      case 9: f.port.restore_ok = false; verified = false; break;
    }
    assert(!f.setup.connected(f.id, verified, c));
    f.setup.cancel();
    assert(f.port.saved == profile('A') && f.port.trial == Profile{});
    assert(f.port.restores == 1 && f.port.commits == (reason == 7 ? 1U : 0U));
    assert(f.owner.status().phase != network::Phase::Online);
    if (reason == 9) {
      assert(f.setup.result() == Result::RestoreFailed);
      f.owner.start(false, {true,true}, 4);
      assert(!f.setup.begin(ble, true, facts(4), 5000));
    }
  }
  for (int reason = 0; reason < 7; ++reason) {
    Fixture f;
    f.open();
    const unsigned char* data = f.next.data();
    std::size_t offset = 0, size = 100;
    switch (reason) {
      case 0: size = 0; break;
      case 1: size = SIZE_MAX; break;
      case 2: data = nullptr; break;
      case 3: offset = 1; break;
      case 4: f.next[1] = 2; break;
      case 5: f.next[99] = 1; break;
      case 6: assert(f.setup.receive(f.id, ble, 0, data, 10, facts(1))); break;
    }
    assert(!f.setup.receive(f.id, ble, offset, data, size, facts(2)));
    assert(f.setup.result() == Result::Cancelled && !f.port.starts);
  }
  Fixture f;
  assert(!f.setup.begin(ble, false, facts(1), 3000));
  f.open();
  auto old = f.id;
  assert(!f.setup.receive(old, ap, 0, f.next.data(), 100, facts(2)));
  assert(f.setup.receive(old, ble, 0, f.next.data(), 30, facts(2)));
  f.setup.poll(facts(30001));
  assert(f.setup.result() == Result::Cancelled && !f.port.starts);
  f.open(ble, 30002);
  assert(!f.setup.receive(old, ble, 0, f.next.data(), 100, facts(30003)));
  assert(f.setup.receive(f.id, ble, 0, f.next.data(), 100, facts(30004)));
  assert(!f.setup.connected(old, true, facts(30005)));
  assert(f.setup.connected(f.id, true, facts(30006)));
  std::cout << "Wi-Fi setup and rollback passed on synthetic profiles\n";
}
