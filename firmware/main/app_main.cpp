#include "ota_boot.hpp"
#include "home.hpp"
#include "diagnostics.hpp"
#include "smartbenchpsu/network_owner.hpp"
#include "smartbenchpsu/safety_core.hpp"
#include "smartbenchpsu/nvs_config_store.hpp"
#include "smartbenchpsu/device_runtime.hpp"

#include "esp_log.h"
#include "esp_timer.h"
#include "esp_task_wdt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace {

constexpr char kTag[] = "smartbenchpsu";
// Run the policy supervisor on every FreeRTOS tick so stale telemetry is
// checked independently of incoming samples. This is not a hard real-time
// deadline and does not establish physical cutoff behavior.
constexpr TickType_t kSupervisorPeriodTicks = 1;

const char* ConfigStatusName(smartbenchpsu::config::LoadStatus status) {
  using smartbenchpsu::config::LoadStatus;
  switch (status) {
    case LoadStatus::Unconfigured:
      return "UNCONFIGURED";
    case LoadStatus::Valid:
      return "VALID";
    case LoadStatus::Corrupt:
      return "CORRUPT";
    case LoadStatus::UnsupportedVersion:
      return "UNSUPPORTED_VERSION";
    case LoadStatus::InvalidValues:
      return "INVALID_VALUES";
    case LoadStatus::StorageError:
      return "STORAGE_ERROR";
  }
  return "UNKNOWN";
}

}  // namespace

extern "C" void app_main() {
  const smartbenchpsu::update::EspBootPort boot_port;
  const auto image = boot_port.running();
  ESP_LOGI(kTag, "OTA running image state=%s (inspection only)",
           smartbenchpsu::update::image_name(image));
  // Persisted limits are only inputs to policy validation. There is no board
  // profile, self-test, interlock, telemetry or physical control path here.
  smartbenchpsu::config::NvsConfigStore config_store;
  auto config_result = smartbenchpsu::config::LoadResult{};
  const esp_err_t nvs_init_error = config_store.initialize();
  if (nvs_init_error == ESP_OK) {
    config_result = config_store.load();
  } else {
    config_result.status = smartbenchpsu::config::LoadStatus::StorageError;
    config_result.storage_error = nvs_init_error;
  }

  const auto runtime_configuration =
      config_result.status == smartbenchpsu::config::LoadStatus::Valid
          ? config_result.config
          : smartbenchpsu::config::DeviceConfig{};
  smartbenchpsu::runtime::DeviceRuntime runtime(runtime_configuration);
  runtime.boot({false, false, false});
  const auto snapshot = runtime.snapshot();
  // SEC-01: no trusted identity or encrypted credential store is installed.
  // A software output request is never proof of physical output-off.
  constexpr smartbenchpsu::network::Security security{};
  smartbenchpsu::network::NetworkOwner network;
  network.start(false, security, esp_timer_get_time() / 1000);
  if (network.status().phase != smartbenchpsu::network::Phase::Offline) {
    ESP_ERROR_CHECK(ESP_FAIL);
  }
  using namespace smartbenchpsu::diagnostics;
  if (locked_status(snapshot, network.status()).empty() ||
      lookup("/diagnostics").bytes.empty() ||
      lookup("/diagnostics.css").bytes.empty() ||
      lookup("/diagnostics.js").bytes.empty()) {
    ESP_ERROR_CHECK(ESP_FAIL);
  }
  ESP_LOGI(kTag, "Managed provisioning locked; home diagnostics use a separate profile");

  ESP_LOGW(kTag,
           "BOOT CHECK: target=ESP32-S3; board_profile=%s; "
           "physical_output_control=%s; "
           "configuration=%s; config_store=%s; self_test=NOT_IMPLEMENTED; "
           "telemetry=UNAVAILABLE; peripheral_io=DISABLED",
           snapshot.hardware_profile_qualified ? "PHYSICALLY_QUALIFIED"
                                               : "UNCONFIGURED_UNQUALIFIED",
           snapshot.output_control_capable ? "CAPABLE" : "DISABLED",
           snapshot.configuration_valid ? "VALID" : "INVALID",
           ConfigStatusName(config_result.status));
  if (config_result.status ==
      smartbenchpsu::config::LoadStatus::StorageError) {
    ESP_LOGE(kTag, "NVS configuration unavailable: %s",
             esp_err_to_name(config_result.storage_error));
  }

  if (snapshot.state != smartbenchpsu::SafetyState::FaultLatched ||
      snapshot.output_requested) {
    ESP_LOGE(kTag, "Safe boot invariant failed; aborting");
    ESP_ERROR_CHECK(ESP_FAIL);
  }

  ESP_LOGI(kTag, "Safety policy is fault-latched; output request is OFF");

  // ESP-IDF initializes the Task Watchdog from sdkconfig. Subscribe this
  // long-running task so a stalled supervisor causes the configured panic and
  // restart. This is a software liveness check, not a physical output cutoff.
  ESP_ERROR_CHECK(esp_task_wdt_add(nullptr));
  ESP_LOGI(kTag, "SB1 %llu boot_locked",
           static_cast<unsigned long long>(esp_timer_get_time() / 1000));
  if (nvs_init_error == ESP_OK) {
    using smartbenchpsu::config::LoadStatus;
    using smartbenchpsu::home::Settings;
    Settings settings = Settings::Rejected;
    switch (config_result.status) {
      case LoadStatus::Valid: settings = Settings::Loaded; break;
      case LoadStatus::Unconfigured: settings = Settings::Default; break;
      case LoadStatus::StorageError: settings = Settings::StorageError; break;
      default: break;
    }
    smartbenchpsu::home::start(snapshot, {image, settings});
  } else {
    ESP_LOGI(kTag, "SB1 %llu storage_failed",
             static_cast<unsigned long long>(esp_timer_get_time() / 1000));
  }
  ESP_LOGI(kTag, "Task Watchdog subscribed; policy poll runs each RTOS tick");

  for (;;) {
    const auto now_ms = static_cast<std::uint64_t>(esp_timer_get_time() / 1000);
    runtime.poll(now_ms);
    smartbenchpsu::home::supervise(runtime.snapshot());
    network.poll(security, false, now_ms);
    ESP_ERROR_CHECK(esp_task_wdt_reset());
    vTaskDelay(kSupervisorPeriodTicks);
  }
}
