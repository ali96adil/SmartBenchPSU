#pragma once

#include "smartbenchpsu/authorization_policy.hpp"
#include "smartbenchpsu/device_runtime.hpp"

#include <array>
#include <optional>

namespace smartbenchpsu::runtime {

struct StatusReply {
  std::uint64_t generation;
  std::uint64_t sequence;
  Snapshot policy;  // Never a claim of measured output state.
};

// Owned by one serialized runtime task. Transport threads must not call this
// concurrently. Only status tickets enter the FIFO. No request bodies, secrets,
// setpoints, enable or fault acknowledgement commands can be stored.
class StatusQueue final {
 public:
  static constexpr std::size_t kCapacity = 8;
  explicit StatusQueue(DeviceRuntime& runtime) : runtime_(runtime) {}

  bool open(const api::RequestContext& verified, std::uint64_t generation,
            std::uint64_t now_ms, std::uint64_t expires_ms) {
    invalidate();
    return runtime_.snapshot().booted &&
           session_.open(verified, generation, now_ms, expires_ms);
  }

  void invalidate() {
    session_.revoke();
    head_ = count_ = 0;
  }

  void reset(std::uint64_t now_ms) {
    invalidate();
    runtime_.watchdog_reset(now_ms);
  }

  bool enqueue(const api::RequestContext& verified, api::RequestStamp stamp);

  std::optional<StatusReply> take(const api::RequestContext& current,
                                  std::uint64_t generation, std::uint64_t now_ms);

  // Local safety paths never depend on a queue slot or network session.
  void local_off() { runtime_.request_disable(); }
  void device_link_lost(std::uint64_t now_ms) {
    invalidate();
    runtime_.communication(false, now_ms);
  }

 private:
  DeviceRuntime& runtime_;
  api::SessionGate session_{};
  std::array<api::RequestStamp, kCapacity> pending_{};
  std::size_t head_{0};
  std::size_t count_{0};
};

}  // namespace smartbenchpsu::runtime
