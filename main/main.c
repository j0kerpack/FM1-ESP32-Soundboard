/*
 * Experiment 1: toolchain. Prints the build identity and what the module
 * reports about itself, then a heartbeat line once a second.
 */
#include <inttypes.h>

#include "esp_app_desc.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_log.h"
#include "esp_psram.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "fm1";

void app_main(void)
{
    const esp_app_desc_t *app = esp_app_get_description();
    ESP_LOGI(TAG, "%s %s, built %s %s, ESP-IDF %s",
             app->project_name, app->version, app->date, app->time, app->idf_ver);

    esp_chip_info_t chip;
    esp_chip_info(&chip);
    ESP_LOGI(TAG, "chip: %d cores, revision v%d.%d",
             chip.cores, chip.revision / 100, chip.revision % 100);

    uint32_t flash_size = 0;
    if (esp_flash_get_size(NULL, &flash_size) == ESP_OK) {
        ESP_LOGI(TAG, "flash: %" PRIu32 " MB", flash_size / (1024 * 1024));
    } else {
        ESP_LOGE(TAG, "flash: size not readable");
    }

    if (esp_psram_is_initialized()) {
        ESP_LOGI(TAG, "psram: %u MB", (unsigned)(esp_psram_get_size() / (1024 * 1024)));
    } else {
        ESP_LOGE(TAG, "psram: not found");
    }

    for (uint32_t seconds = 0;; seconds++) {
        ESP_LOGI(TAG, "alive %" PRIu32 " s", seconds);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
