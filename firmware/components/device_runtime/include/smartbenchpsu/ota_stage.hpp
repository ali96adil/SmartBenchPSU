#pragma once

#include "smartbenchpsu/ota_policy.hpp"

#include <array>
#include <cstddef>

namespace smartbenchpsu::update {

using Digest = std::array<std::uint8_t, 32>;

// A verified source manifest binds digest, length, version and target.
// Writes may touch only an inactive partition. Never change the boot target
// before verify_inactive has checked the exact stored bytes and signed image.
class StagePort {
 public:
  virtual ~StagePort() = default;
  virtual bool begin_inactive(std::size_t bytes) = 0;
  virtual bool append(const std::uint8_t* data, std::size_t size) = 0;
  virtual bool verify_inactive(const Digest& digest, std::size_t bytes,
                               std::uint32_t version) = 0;
  virtual bool select_verified() = 0;
  virtual bool abandon_inactive() = 0;
};

enum class Transfer { Idle, Writing, Verified, Selected, Aborted, RecoveryRequired };

// One transfer per instance. Port must outlive the transfer.
class Staging final {
 public:
  explicit Staging(StagePort& port) : port_(port) {}
  ~Staging() { cancel(); }
  Staging(const Staging&) = delete;
  Staging& operator=(const Staging&) = delete;
  bool begin(const CandidateFacts& facts, const Digest& digest, std::size_t length,
             std::uint64_t now, std::uint64_t timeout_ms);
  bool write(std::size_t offset, const std::uint8_t* data, std::size_t size,
             std::uint64_t now, bool off_confirmed);
  bool select(std::uint64_t now, bool off_confirmed);
  void poll(std::uint64_t now, bool off_confirmed);
  void cancel();
  Transfer state() const { return state_; }

 private:
  StagePort& port_;
  Transfer state_{Transfer::Idle};
  Digest digest_{};
  std::uint32_t version_{};
  std::size_t total_{}, written_{};
  std::uint64_t last_{}, deadline_{};
};

}  // namespace smartbenchpsu::update
