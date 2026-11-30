#include "smartbenchpsu/safety_core.hpp"

#include "esp_log.h"
#include "esp_task_wdt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace {

constexpr char kTag[] = "smartbenchpsu";
constexpr TickType_t kWatchdogFeedPeriod = pdMS_TO_TICKS(1000);

}  // namespace

extern "C" void app_main() {
  // No qualified board profile or physical limits exist yet. An empty policy
  // configuration must remain latched and output-off; this scaffold deliberately
  // initializes no GPIO, UART, network service, or power-control path.
  smartbenchpsu::SafetyCore policy({});
  policy.startup(false, false, false);

  ESP_LOGW(kTag,
           "BOOT CHECK: target=ESP32-S3; board_profile=UNQUALIFIED; "
           "configuration=%s; self_test=NOT_IMPLEMENTED; telemetry=UNAVAILABLE; "
           "peripheral_io=DISABLED",
           policy.valid_configuration() ? "VALID" : "INVALID");

  if (policy.state() != smartbenchpsu::SafetyState::FaultLatched ||
      policy.output_requested()) {
    ESP_LOGE(kTag, "Safe boot invariant failed; aborting");
    ESP_ERROR_CHECK(ESP_FAIL);
  }

  ESP_LOGI(kTag, "Safety policy is fault-latched; output request is OFF");

  // ESP-IDF initializes the Task Watchdog from sdkconfig. Subscribe this
  // long-running task so a stalled supervisor causes the configured panic and
  // restart. This is a software liveness check, not a physical output cutoff.
  ESP_ERROR_CHECK(esp_task_wdt_add(nullptr));
  ESP_LOGI(kTag, "Task Watchdog subscribed; feeding every 1000 ms");

  for (;;) {
    ESP_ERROR_CHECK(esp_task_wdt_reset());
    vTaskDelay(kWatchdogFeedPeriod);
  }
}
