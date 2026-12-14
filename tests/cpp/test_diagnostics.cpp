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
  std::cout << fixture << '\n';
}
