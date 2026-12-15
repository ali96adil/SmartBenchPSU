#include "smartbenchpsu/network_owner.hpp"
#include <cassert>

using namespace smartbenchpsu::network;
using smartbenchpsu::provisioning::Transport;

int main() {
  const Security ok{true, true};
  NetworkOwner n;
  n.start(true, {}, 0);
  assert(n.status().phase == Phase::Offline);
  n.start(true, ok, 0);
  const auto first = n.status().generation;
  assert(!n.pair(Transport::SetupAccessPoint, true, ok, true, 1, 100));
  assert(!n.station_result(first, true, ok, 15000));
  assert(n.status().phase == Phase::Backoff);
  n.poll(ok, true, 15999);
  assert(n.status().attempts == 1);
  n.poll(ok, true, 16000);
  assert(n.status().attempts == 2);
  assert(!n.station_result(first, true, ok, 16001));
  assert(!n.station_result(n.status().generation, false, ok, 16002));
  n.poll(ok, true, 18001);
  assert(n.status().phase == Phase::Backoff);
  n.poll(ok, true, 18002);
  assert(n.status().attempts == 3);
  n.poll(ok, true, 33002);
  assert(n.status().phase == Phase::SetupRequired);
  assert(!n.pair(Transport::SetupAccessPoint, false, ok, true, 33002, 100));
  assert(!n.pair(Transport::SetupAccessPoint, true, ok, false, 33002, 100));
  assert(n.pair(Transport::SetupAccessPoint, true, ok, true, 33002, 100));
  const auto ap = n.status().generation;
  assert(!n.finish_pairing(ap, true, true, ok, true, 33102));
  assert(n.status().phase == Phase::SetupRequired);
  assert(n.pair(Transport::Ble, true, ok, true, 33103, 100));
  const auto ble = n.status().generation;
  assert(!n.finish_pairing(ap, true, true, ok, true, 33104));
  assert(!n.finish_pairing(ble, false, true, ok, true, 33105));
  assert(!n.finish_pairing(ble, true, false, ok, true, 33106));
  assert(n.finish_pairing(ble, true, true, ok, true, 33107));
  assert(n.status().phase == Phase::Online);
  assert(!n.disconnected(ble, ok, 33108));
  assert(n.disconnected(n.status().generation, ok, 33109));
  assert(n.status().attempts == 1);
  assert(n.station_result(n.status().generation, true, ok, 33110));
  n.poll({true, false}, true, 33111);
  assert(n.status().phase == Phase::Offline);
  n.start(false, ok, 34000);
  assert(n.pair(Transport::Ble, true, ok, true, 34000, 200));
  n.poll(ok, false, 34001);
  assert(n.status().phase == Phase::SetupRequired);
  n.poll(ok, true, 34000);
  assert(n.status().phase == Phase::Offline);
  n.start(true, ok, UINT64_MAX);
  assert(n.status().phase == Phase::Offline);
}
