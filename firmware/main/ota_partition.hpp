#pragma once
#include "smartbenchpsu/signed_update.hpp"
#include "esp_ota_ops.h"

namespace smartbenchpsu::update {
// Single owner. Trust and signed metadata must remain immutable for the transfer.
// Construct only after layout and recovery qualification. No default activation.
class PartitionStage final : public StagePort, private ImageReader {
 public:
  PartitionStage(Trust trust, Bytes header, Bytes signature, bool qualified)
      : trust_(trust), header_(header), signature_(signature), qualified_(qualified) {}
  PartitionStage(const PartitionStage&) = delete;
  PartitionStage& operator=(const PartitionStage&) = delete;
  ~PartitionStage() override { abandon_inactive(); }
  bool begin_inactive(std::size_t bytes) override;
  bool append(const std::uint8_t* data, std::size_t count) override;
  bool verify_inactive(const Digest&, std::size_t, std::uint32_t) override;
  bool select_verified() override;
  bool abandon_inactive() override;
 private:
  std::size_t length() const override { return total_; }
  bool read(std::size_t, std::uint8_t*, std::size_t) override;
  Trust trust_;
  Bytes header_, signature_;
  bool qualified_, active_{}, verified_{}, used_{};
  esp_ota_handle_t handle_{};
  const esp_partition_t* target_{};
  std::size_t total_{}, written_{};
};
}  // namespace smartbenchpsu::update
