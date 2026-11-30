#include "smartbenchpsu/safety_core.hpp"

#include "esp_log.h"

#include <cstdlib>

namespace {

constexpr char kTag[] = "smartbenchpsu";

}  // namespace

extern "C" void app_main() {
  // No qualified board profile or physical limits exist yet. An empty policy
  // configuration must remain latched and output-off; this scaffold deliberately
  // initializes no GPIO, UART, network service, or power-control path.
  smartbenchpsu::SafetyCore policy({});
  policy.startup(false, false, false);

  if (policy.state() != smartbenchpsu::SafetyState::FaultLatched ||
      policy.output_requested()) {
    ESP_LOGE(kTag, "Safe boot invariant failed");
    std::abort();
  }

  ESP_LOGI(kTag,
           "Firmware build scaffold; no board profile, GPIO, UART, network, "
           "or output control is enabled");
  ESP_LOGI(kTag, "Safety policy is latched with output request OFF");
}
