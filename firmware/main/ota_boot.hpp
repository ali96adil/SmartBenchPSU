#pragma once

#include "smartbenchpsu/ota_trial.hpp"

namespace smartbenchpsu::update {

// No mutation permission in development builds. Startup calls running() only.
class EspBootPort final : public BootPort {
 public:
  explicit EspBootPort(bool qualified = false) : qualified_(qualified) {}
  Image running() const override;
  bool recovery_available() const override;
  bool confirm() override;
  bool request_rollback() override;

 private:
  const bool qualified_;
};

const char* image_name(Image image);

}  // namespace smartbenchpsu::update
