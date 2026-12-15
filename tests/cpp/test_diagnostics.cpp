#include "home.hpp"
#include "diagnostics.hpp"

#include <cassert>
#include <iostream>

using namespace smartbenchpsu;

int main() {
  runtime::Snapshot s{};
  network::Status n{};
  assert(diagnostics::locked_status(s, n).empty());
  s.booted = true;
  s.state = SafetyState::FaultLatched;
  const auto fixture = diagnostics::locked_status(s, n);
  assert(!fixture.empty());
  assert(fixture.find("\"physical_output\":null") != std::string_view::npos);
  s.output_requested = true;
  assert(diagnostics::locked_status(s, n).empty());
  s.output_requested = false;
  s.output_control_capable = true;
  assert(diagnostics::locked_status(s, n).empty());
  s.output_control_capable = false;
  n.phase = network::Phase::Online;
  assert(diagnostics::locked_status(s, n).empty());
  using namespace home;
  assert(safe_snapshot(s));
  for (const char* path : {"/","/diagnostics","/diagnostics.js","/diagnostics.css","/api/v1/diagnostics"}) {
    assert(route("GET", path, 0) != Route::Reject);
    assert(route("POST", path, 0) == Route::Reject);
    assert(route("GET", path, 1) == Route::Reject);
  }
  for (const char* path : {"/api/v1/output","/api/v1/scpi","/api/v1/setpoints","/diagnostics?x","/../","/ota"})
    assert(route("GET", path, 0) == Route::Reject);
  s.output_control_capable = true;
  assert(!safe_snapshot(s));
  s.output_control_capable = false;
  s.output_requested = true;
  assert(!safe_snapshot(s));
  s.output_requested = false;
  s.state = SafetyState::Ready;
  assert(!safe_snapshot(s));
  char buffer[384]{};
  const home::Metrics m{UINT64_MAX, UINT32_MAX, UINT32_MAX};
  assert(home::status(true, m, buffer, sizeof(buffer)).find("private_ap") != std::string_view::npos);
  assert(home::status(false, m, buffer, sizeof(buffer)).find("station") != std::string_view::npos);
  assert(home::status(false, m, buffer, 8).empty() && !buffer[0]);
  assert(home::status(false, m, nullptr, 0).empty());
  auto timed = m;
  timed.fallback_seconds = 600;
  timed.station_restarts = UINT32_MAX;
  timed.boot = {update::Image::Pending, home::Settings::StorageError};
  const auto report = home::status(true, timed, buffer, sizeof(buffer));
  assert(report.find(R"("boot_image":"pending","settings":"storage_error")") != std::string_view::npos);
  assert(home::status(true, timed, buffer, sizeof(buffer)).find(R"("station_restarts":4294967295)") != std::string_view::npos);
  assert(home::status(true, timed, buffer, sizeof(buffer)).find(R"("fallback_remaining_s":600)") != std::string_view::npos);
  assert(home::status(false, timed, buffer, sizeof(buffer)).empty());
  timed.fallback_seconds++;
  assert(home::status(true, timed, buffer, sizeof(buffer)).empty());
  Profile profile{};
  assert(!valid(profile));
  profile[0] = profile[1] = profile[2] = 1;
  profile[3] = 8;
  profile[4] = 'X';
  for (int i = 0; i < 8; ++i) profile[36+i] = 'a';
  assert(valid(profile));
  profile[1] = 2;
  assert(!valid(profile));
  profile[3] = 16;
  for (int i = 8; i < 16; ++i) profile[36+i] = 'b';
  assert(valid(profile));
  for (int i : {0, 1, 2, 3, 35, 99}) {
    auto bad = profile;
    bad[i] = 255;
    assert(!valid(bad));
  }
  std::cout << fixture << '\n';
}
