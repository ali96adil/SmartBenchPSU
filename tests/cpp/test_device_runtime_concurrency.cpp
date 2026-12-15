#include "smartbenchpsu/device_runtime.hpp"

#include <atomic>
#include <cstdint>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

using namespace smartbenchpsu;
using namespace smartbenchpsu::runtime;

namespace {
config::DeviceConfig test_config() {
  config::DeviceConfig config{};
  config.limits = {5.0F, 2.0F, 10.0F, 65.0F, 100U};
  return config;
}

config::HardwareProfile test_profile() {
  auto profile = config::HardwareProfile{};
  profile.qualification = config::ProfileQualification::PhysicallyQualified;
  profile.profile_id[0] = 'T';
  profile.board_revision[0] = 'R';
  profile.qualification_record[0] = 'D';
  profile.capabilities.physical_output_control = true;
  profile.isolation_verified = true;
  profile.independent_cutoff_verified = true;
  profile.independent_ovp_verified = true;
  profile.output_control_path_verified = true;
  return profile;
}
}  // namespace

int main() {
  DeviceRuntime runtime(test_config(), test_profile());
  if (runtime.boot({true, true, true}) != BootResult::StartedReady ||
      !runtime.setpoints(1.0F, 0.5F) ||
      !runtime.observe({1.0F, 0.1F, 25.0F, 10U, 1U}, 10U) ||
      !runtime.request_enable(10U)) {
    std::cerr << "runtime fixture failed to enter its simulated enabled state\n";
    return 1;
  }

  // Production callers must provide this serialization or use one owner task.
  std::mutex owner_lock;
  std::atomic<bool> invariant_failed{false};
  auto inspect = [&]() {
    const Snapshot state = runtime.snapshot();
    if (state.output_requested &&
        (state.state != SafetyState::OutputEnabled ||
         state.fault != SafetyFault::None)) {
      invariant_failed.store(true, std::memory_order_relaxed);
    }
  };

  std::vector<std::thread> callers;
  for (unsigned int worker = 0U; worker < 6U; ++worker) {
    callers.emplace_back([&, worker]() {
      for (unsigned int iteration = 0U; iteration < 500U; ++iteration) {
        std::lock_guard<std::mutex> lock(owner_lock);
        (void)runtime.request_enable(20U + (worker % 2U));
        inspect();
      }
    });
  }
  callers.emplace_back([&]() {
    std::lock_guard<std::mutex> lock(owner_lock);
    runtime.communication(false, 30U);
    inspect();
  });
  callers.emplace_back([&]() {
    std::lock_guard<std::mutex> lock(owner_lock);
    runtime.watchdog_reset(40U);
    inspect();
  });
  callers.emplace_back([&]() {
    for (unsigned int iteration = 0U; iteration < 500U; ++iteration) {
      std::lock_guard<std::mutex> lock(owner_lock);
      inspect();
    }
  });

  for (auto& caller : callers) caller.join();

  const Snapshot final = runtime.snapshot();
  if (invariant_failed.load(std::memory_order_relaxed) || final.booted ||
      final.output_requested || final.state != SafetyState::BootSafe) {
    std::cerr << "serialized runtime invariant failed after concurrent callers\n";
    return 1;
  }
  std::cout << "Serialized runtime concurrency checks PASS\n";
  return 0;
}
