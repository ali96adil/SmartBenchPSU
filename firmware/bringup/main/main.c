#include <stdint.h>
#include "esp_err.h"
#include "esp_flash.h"
#include "esp_log.h"
#include "esp_psram.h"
#include "esp_system.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// First-boot diagnostics only. No GPIO, network, NVS or power control.
void app_main(void)
{
    uint32_t flash_size = 0;
    esp_err_t flash_status = esp_flash_get_size(NULL, &flash_size);
    ESP_LOGI("bringup", "flash_status=%s flash_bytes=%lu psram_ready=%d psram_bytes=%u reset_reason=%d",
             esp_err_to_name(flash_status), (unsigned long)flash_size,
             esp_psram_is_initialized(), (unsigned)esp_psram_get_size(), (int)esp_reset_reason());
    ESP_ERROR_CHECK(esp_task_wdt_add(NULL));
    for (;;) {
        ESP_ERROR_CHECK(esp_task_wdt_reset());
        ESP_LOGI("bringup", "uptime_ms=%lld free_heap=%lu",
                 (long long)(esp_timer_get_time() / 1000), (unsigned long)esp_get_free_heap_size());
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
