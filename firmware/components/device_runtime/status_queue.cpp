#include "smartbenchpsu/status_queue.hpp"

namespace smartbenchpsu::runtime {

bool StatusQueue::enqueue(const api::RequestContext& verified, api::RequestStamp stamp) {
  const auto decision = api::authorize(verified, api::Command::ReadTelemetry);
  // Consume even a full-queue request so it cannot be replayed later.
  if (session_.check(decision, stamp) != api::Decision::AllowReadOnly ||
      count_ == kCapacity) return false;
  pending_[(head_ + count_) % kCapacity] = stamp;
  ++count_;
  return true;
}

std::optional<StatusReply> StatusQueue::take(const api::RequestContext& current,
                                std::uint64_t generation, std::uint64_t now_ms) {
  if (count_ == 0) return std::nullopt;
  const auto stamp = pending_[head_];
  if (stamp.generation != generation) return std::nullopt;
  if (!session_.allow_event(current, stamp.generation, now_ms) ||
      !runtime_.snapshot().booted) {
    invalidate();
    return std::nullopt;
  }
  head_ = (head_ + 1) % kCapacity;
  --count_;
  runtime_.poll(now_ms);
  return StatusReply{stamp.generation, stamp.sequence, runtime_.snapshot()};
}

}  // namespace smartbenchpsu::runtime
