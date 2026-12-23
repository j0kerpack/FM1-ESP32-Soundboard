/*
 * Experiment 2: I2S alone. Plays a 1 kHz sine at 44.1 kHz, 16-bit stereo,
 * through the PCM5102A, and logs how many frames went out per interval.
 */
#include <inttypes.h>
#include <math.h>

#include "driver/i2s_std.h"
#include "esp_app_desc.h"
#include "esp_chip_info.h"
#include "esp_check.h"
#include "esp_flash.h"
#include "esp_log.h"
#include "esp_psram.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/*
 * Wiring to the PCM5102A module. These three pins go to nothing else on the
 * board; GPIO 4 to 18 are avoided because they run to the camera connector.
 */
#define PIN_I2S_BCK   GPIO_NUM_1
#define PIN_I2S_DATA  GPIO_NUM_42
#define PIN_I2S_LRCK  GPIO_NUM_41

#define SAMPLE_RATE   44100
#define TONE_HZ       1000
/* 441 frames hold exactly ten periods of 1 kHz at 44.1 kHz */
#define TABLE_FRAMES  441
/* -20 dBFS: about 0.2 V RMS at the DAC's line output, safe on headphones */
#define AMPLITUDE     3277
#define REPORT_SECONDS 5

static const char *TAG = "fm1";

static i2s_chan_handle_t s_tx;
static int16_t s_table[TABLE_FRAMES * 2];
static volatile uint32_t s_underruns;

/* Called from the I2S interrupt when the driver ran out of data to send */
static bool IRAM_ATTR on_send_queue_overflow(i2s_chan_handle_t handle, i2s_event_data_t *event, void *ctx)
{
    s_underruns++;
    return false;
}

static void print_identity(void)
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
}

static esp_err_t i2s_start(void)
{
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan_cfg.auto_clear_after_cb = true;  /* silence, not a repeated buffer, on underrun */
    ESP_RETURN_ON_ERROR(i2s_new_channel(&chan_cfg, &s_tx, NULL), TAG, "i2s_new_channel");

    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,  /* the PCM5102A makes its clock from BCK */
            .bclk = PIN_I2S_BCK,
            .ws = PIN_I2S_LRCK,
            .dout = PIN_I2S_DATA,
            .din = I2S_GPIO_UNUSED,
        },
    };
    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(s_tx, &std_cfg), TAG, "i2s_channel_init_std_mode");

    i2s_event_callbacks_t callbacks = { .on_send_q_ovf = on_send_queue_overflow };
    ESP_RETURN_ON_ERROR(i2s_channel_register_event_callback(s_tx, &callbacks, NULL), TAG, "register callback");
    ESP_RETURN_ON_ERROR(i2s_channel_enable(s_tx), TAG, "i2s_channel_enable");

    ESP_LOGI(TAG, "i2s: %d Hz, 16-bit stereo, BCK=GPIO%d LRCK=GPIO%d DATA=GPIO%d, no MCLK",
             SAMPLE_RATE, PIN_I2S_BCK, PIN_I2S_LRCK, PIN_I2S_DATA);
    return ESP_OK;
}

static void tone_task(void *arg)
{
    for (int i = 0; i < TABLE_FRAMES; i++) {
        int16_t sample = (int16_t)lrint(AMPLITUDE * sin(2.0 * M_PI * TONE_HZ * i / SAMPLE_RATE));
        s_table[2 * i] = sample;      /* left */
        s_table[2 * i + 1] = sample;  /* right */
    }
    ESP_LOGI(TAG, "tone: %d Hz on both channels, peak %d of 32767 (-20 dBFS)", TONE_HZ, AMPLITUDE);

    uint64_t frames = 0, last_frames = 0;
    int64_t last_us = esp_timer_get_time();
    uint32_t write_errors = 0;

    for (;;) {
        size_t written = 0;
        esp_err_t err = i2s_channel_write(s_tx, s_table, sizeof(s_table), &written, 1000);
        if (err != ESP_OK) {
            write_errors++;
        }
        frames += written / 4;

        int64_t now_us = esp_timer_get_time();
        if (now_us - last_us >= REPORT_SECONDS * 1000000LL) {
            double rate = (frames - last_frames) * 1e6 / (double)(now_us - last_us);
            ESP_LOGI(TAG, "i2s: %" PRIu64 " frames total, %.1f frames/s, underruns %" PRIu32 ", write errors %" PRIu32,
                     frames, rate, s_underruns, write_errors);
            last_frames = frames;
            last_us = now_us;
        }
    }
}

void app_main(void)
{
    print_identity();
    if (i2s_start() != ESP_OK) {
        ESP_LOGE(TAG, "i2s: start failed, no tone");
        return;
    }
    xTaskCreate(tone_task, "tone", 4096, NULL, 5, NULL);
}
