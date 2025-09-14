#include "thermostat.h"
#include "esp_log.h"
#include "nvs.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

static const char *TAG = "THERMOSTAT";

// Global variables
thermostat_config_t g_thermostat_config = {
    .target_temp = 22.0f,
    .current_temp = 20.0f,
    .hysteresis = 1.0f,
    .state = THERMOSTAT_OFF,
    .auto_mode = false,
    .min_temp = 10.0f,
    .max_temp = 35.0f
};

thermostat_ui_t g_thermostat_ui = {0};

// Task handles
static TaskHandle_t thermostat_task_handle = NULL;
static TaskHandle_t temp_sensor_task_handle = NULL;

// ADC handles
static adc_oneshot_unit_handle_t adc1_handle;
static adc_cali_handle_t adc1_cali_handle = NULL;

void thermostat_init(void)
{
    ESP_LOGI(TAG, "Initializing thermostat...");

    // Configure GPIO pins
    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << HEATER_GPIO) | (1ULL << COOLER_GPIO) | (1ULL << LED_GPIO),
        .pull_down_en = 0,
        .pull_up_en = 0,
    };
    gpio_config(&io_conf);

    // Configure ADC for temperature sensor
    adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = ADC_UNIT_1,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config1, &adc1_handle));

    adc_oneshot_chan_cfg_t config = {
        .bitwidth = ADC_BITWIDTH_12,
        .atten = ADC_ATTEN_DB_12,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, TEMP_SENSOR_ADC_CHANNEL, &config));

    // Calibrate ADC
    adc_cali_curve_fitting_config_t cali_config = {
        .unit_id = ADC_UNIT_1,
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_12,
    };
    adc_cali_create_scheme_curve_fitting(&cali_config, &adc1_cali_handle);

    // Load settings from NVS
    thermostat_load_settings();

    // Initialize UI
    thermostat_create_ui();

    ESP_LOGI(TAG, "Thermostat initialized successfully");
}

void thermostat_start(void)
{
    ESP_LOGI(TAG, "Starting thermostat tasks...");

    // Create thermostat control task on CPU 1
    xTaskCreatePinnedToCore(thermostat_task, "thermostat_task", 8192, NULL, 3, &thermostat_task_handle, 1);
    
    // Create temperature sensor task on CPU 1
    xTaskCreatePinnedToCore(temperature_sensor_task, "temp_sensor_task", 4096, NULL, 2, &temp_sensor_task_handle, 1);

    ESP_LOGI(TAG, "Thermostat tasks started");
}

void thermostat_stop(void)
{
    if (thermostat_task_handle) {
        vTaskDelete(thermostat_task_handle);
        thermostat_task_handle = NULL;
    }
    
    if (temp_sensor_task_handle) {
        vTaskDelete(temp_sensor_task_handle);
        temp_sensor_task_handle = NULL;
    }
}

void thermostat_create_ui(void)
{
    // Create main screen
    g_thermostat_ui.main_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(g_thermostat_ui.main_screen, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(g_thermostat_ui.main_screen, lv_color_hex(0x001122), 0);

    // Create temperature display
    g_thermostat_ui.temp_label = lv_label_create(g_thermostat_ui.main_screen);
    lv_obj_set_style_text_font(g_thermostat_ui.temp_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(g_thermostat_ui.temp_label, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(g_thermostat_ui.temp_label, "20.0°C");
    lv_obj_align(g_thermostat_ui.temp_label, LV_ALIGN_TOP_MID, 0, 20);

    // Create target temperature display
    g_thermostat_ui.target_temp_label = lv_label_create(g_thermostat_ui.main_screen);
    lv_obj_set_style_text_font(g_thermostat_ui.target_temp_label, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(g_thermostat_ui.target_temp_label, lv_color_hex(0x00FF00), 0);
    lv_label_set_text(g_thermostat_ui.target_temp_label, "Target: 22.0°C");
    lv_obj_align(g_thermostat_ui.target_temp_label, LV_ALIGN_TOP_MID, 0, 60);

    // Create state display
    g_thermostat_ui.state_label = lv_label_create(g_thermostat_ui.main_screen);
    lv_obj_set_style_text_font(g_thermostat_ui.state_label, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(g_thermostat_ui.state_label, lv_color_hex(0xFF0000), 0);
    lv_label_set_text(g_thermostat_ui.state_label, "OFF");
    lv_obj_align(g_thermostat_ui.state_label, LV_ALIGN_TOP_MID, 0, 100);

    // Create temperature slider
    g_thermostat_ui.temp_slider = lv_slider_create(g_thermostat_ui.main_screen);
    lv_obj_set_width(g_thermostat_ui.temp_slider, 200);
    lv_slider_set_range(g_thermostat_ui.temp_slider, 10, 35);
    lv_slider_set_value(g_thermostat_ui.temp_slider, (int)g_thermostat_config.target_temp, LV_ANIM_OFF);
    lv_obj_align(g_thermostat_ui.temp_slider, LV_ALIGN_CENTER, 0, -20);
    lv_obj_add_event_cb(g_thermostat_ui.temp_slider, temp_slider_cb, LV_EVENT_VALUE_CHANGED, NULL);

    // Create mode button
    g_thermostat_ui.mode_btn = lv_btn_create(g_thermostat_ui.main_screen);
    lv_obj_set_size(g_thermostat_ui.mode_btn, 100, 40);
    lv_obj_align(g_thermostat_ui.mode_btn, LV_ALIGN_BOTTOM_LEFT, 20, -20);
    lv_obj_t *mode_label = lv_label_create(g_thermostat_ui.mode_btn);
    lv_label_set_text(mode_label, "MODE");
    lv_obj_center(mode_label);
    lv_obj_add_event_cb(g_thermostat_ui.mode_btn, mode_btn_cb, LV_EVENT_CLICKED, NULL);

    // Create up button
    g_thermostat_ui.up_btn = lv_btn_create(g_thermostat_ui.main_screen);
    lv_obj_set_size(g_thermostat_ui.up_btn, 60, 40);
    lv_obj_align(g_thermostat_ui.up_btn, LV_ALIGN_BOTTOM_MID, -40, -20);
    lv_obj_t *up_label = lv_label_create(g_thermostat_ui.up_btn);
    lv_label_set_text(up_label, "+");
    lv_obj_center(up_label);
    lv_obj_add_event_cb(g_thermostat_ui.up_btn, up_btn_cb, LV_EVENT_CLICKED, NULL);

    // Create down button
    g_thermostat_ui.down_btn = lv_btn_create(g_thermostat_ui.main_screen);
    lv_obj_set_size(g_thermostat_ui.down_btn, 60, 40);
    lv_obj_align(g_thermostat_ui.down_btn, LV_ALIGN_BOTTOM_MID, 40, -20);
    lv_obj_t *down_label = lv_label_create(g_thermostat_ui.down_btn);
    lv_label_set_text(down_label, "-");
    lv_obj_center(down_label);
    lv_obj_add_event_cb(g_thermostat_ui.down_btn, down_btn_cb, LV_EVENT_CLICKED, NULL);

    // Create settings button
    g_thermostat_ui.settings_btn = lv_btn_create(g_thermostat_ui.main_screen);
    lv_obj_set_size(g_thermostat_ui.settings_btn, 100, 40);
    lv_obj_align(g_thermostat_ui.settings_btn, LV_ALIGN_BOTTOM_RIGHT, -20, -20);
    lv_obj_t *settings_label = lv_label_create(g_thermostat_ui.settings_btn);
    lv_label_set_text(settings_label, "SET");
    lv_obj_center(settings_label);
    lv_obj_add_event_cb(g_thermostat_ui.settings_btn, settings_btn_cb, LV_EVENT_CLICKED, NULL);
}

void thermostat_update_ui(void)
{
    static float last_temp = -999.0f;
    static thermostat_state_t last_state = -1;
    char temp_str[32];
    char state_str[16];

    // Only update temperature if it changed significantly (0.1°C threshold)
    if (fabsf(g_thermostat_config.current_temp - last_temp) >= 0.1f) {
        snprintf(temp_str, sizeof(temp_str), "%.1f°C", g_thermostat_config.current_temp);
        lv_label_set_text(g_thermostat_ui.temp_label, temp_str);
        last_temp = g_thermostat_config.current_temp;
    }

    // Only update state if it changed
    if (g_thermostat_config.state != last_state) {
        switch (g_thermostat_config.state) {
            case THERMOSTAT_OFF:
                strcpy(state_str, "OFF");
                lv_obj_set_style_text_color(g_thermostat_ui.state_label, lv_color_hex(0x808080), 0);
                break;
            case THERMOSTAT_HEATING:
                strcpy(state_str, "HEATING");
                lv_obj_set_style_text_color(g_thermostat_ui.state_label, lv_color_hex(0xFF0000), 0);
                break;
            case THERMOSTAT_COOLING:
                strcpy(state_str, "COOLING");
                lv_obj_set_style_text_color(g_thermostat_ui.state_label, lv_color_hex(0x0000FF), 0);
                break;
            case THERMOSTAT_AUTO:
                strcpy(state_str, "AUTO");
                lv_obj_set_style_text_color(g_thermostat_ui.state_label, lv_color_hex(0x00FF00), 0);
                break;
        }
        lv_label_set_text(g_thermostat_ui.state_label, state_str);
        last_state = g_thermostat_config.state;
    }
}

void thermostat_control_heating(void)
{
    if (g_thermostat_config.current_temp < g_thermostat_config.target_temp - g_thermostat_config.hysteresis) {
        gpio_set_level(HEATER_GPIO, 1);
        gpio_set_level(COOLER_GPIO, 0);
        g_thermostat_config.state = THERMOSTAT_HEATING;
        gpio_set_level(LED_GPIO, 1);
    } else if (g_thermostat_config.current_temp > g_thermostat_config.target_temp + g_thermostat_config.hysteresis) {
        gpio_set_level(HEATER_GPIO, 0);
        gpio_set_level(COOLER_GPIO, 1);
        g_thermostat_config.state = THERMOSTAT_COOLING;
        gpio_set_level(LED_GPIO, 1);
    } else {
        gpio_set_level(HEATER_GPIO, 0);
        gpio_set_level(COOLER_GPIO, 0);
        g_thermostat_config.state = THERMOSTAT_AUTO;
        gpio_set_level(LED_GPIO, 0);
    }
}

void thermostat_control_cooling(void)
{
    if (g_thermostat_config.current_temp > g_thermostat_config.target_temp + g_thermostat_config.hysteresis) {
        gpio_set_level(COOLER_GPIO, 1);
        gpio_set_level(HEATER_GPIO, 0);
        g_thermostat_config.state = THERMOSTAT_COOLING;
        gpio_set_level(LED_GPIO, 1);
    } else if (g_thermostat_config.current_temp < g_thermostat_config.target_temp - g_thermostat_config.hysteresis) {
        gpio_set_level(COOLER_GPIO, 0);
        gpio_set_level(HEATER_GPIO, 1);
        g_thermostat_config.state = THERMOSTAT_HEATING;
        gpio_set_level(LED_GPIO, 1);
    } else {
        gpio_set_level(HEATER_GPIO, 0);
        gpio_set_level(COOLER_GPIO, 0);
        g_thermostat_config.state = THERMOSTAT_AUTO;
        gpio_set_level(LED_GPIO, 0);
    }
}

void thermostat_update_temperature(void)
{
    int adc_reading;
    int voltage = 0;
    
    // Read ADC value
    ESP_ERROR_CHECK(adc_oneshot_read(adc1_handle, TEMP_SENSOR_ADC_CHANNEL, &adc_reading));
    
    // Convert to voltage
    if (adc1_cali_handle) {
        ESP_ERROR_CHECK(adc_cali_raw_to_voltage(adc1_cali_handle, adc_reading, &voltage));
    } else {
        // Fallback calculation if calibration is not available
        voltage = adc_reading * 3300 / 4095; // 3.3V reference, 12-bit ADC
    }
    
    // Convert to temperature (this is a simple linear conversion - adjust for your sensor)
    g_thermostat_config.current_temp = (voltage * 0.1f) + TEMP_OFFSET;
    
    // Clamp temperature to reasonable range
    if (g_thermostat_config.current_temp < -10.0f) g_thermostat_config.current_temp = -10.0f;
    if (g_thermostat_config.current_temp > 50.0f) g_thermostat_config.current_temp = 50.0f;
}

void thermostat_save_settings(void)
{
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open("thermostat", NVS_READWRITE, &nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error opening NVS handle: %s", esp_err_to_name(err));
        return;
    }

    nvs_set_u32(nvs_handle, "target_temp", (uint32_t)(g_thermostat_config.target_temp * 10));
    nvs_set_u32(nvs_handle, "hysteresis", (uint32_t)(g_thermostat_config.hysteresis * 10));
    nvs_set_u8(nvs_handle, "state", (uint8_t)g_thermostat_config.state);
    nvs_set_u8(nvs_handle, "auto_mode", g_thermostat_config.auto_mode ? 1 : 0);

    nvs_commit(nvs_handle);
    nvs_close(nvs_handle);
    ESP_LOGI(TAG, "Settings saved");
}

void thermostat_load_settings(void)
{
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open("thermostat", NVS_READONLY, &nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Error opening NVS handle: %s", esp_err_to_name(err));
        return;
    }

    uint32_t target_temp, hysteresis;
    uint8_t state, auto_mode;

    err = nvs_get_u32(nvs_handle, "target_temp", &target_temp);
    if (err == ESP_OK) {
        g_thermostat_config.target_temp = target_temp / 10.0f;
    }

    err = nvs_get_u32(nvs_handle, "hysteresis", &hysteresis);
    if (err == ESP_OK) {
        g_thermostat_config.hysteresis = hysteresis / 10.0f;
    }

    err = nvs_get_u8(nvs_handle, "state", &state);
    if (err == ESP_OK) {
        g_thermostat_config.state = (thermostat_state_t)state;
    }

    err = nvs_get_u8(nvs_handle, "auto_mode", &auto_mode);
    if (err == ESP_OK) {
        g_thermostat_config.auto_mode = (auto_mode != 0);
    }

    nvs_close(nvs_handle);
    ESP_LOGI(TAG, "Settings loaded");
}

// UI Callback functions
void temp_slider_cb(lv_event_t *e)
{
    lv_obj_t *slider = lv_event_get_target(e);
    int32_t value = lv_slider_get_value(slider);
    g_thermostat_config.target_temp = (float)value;
    thermostat_save_settings();
}

void mode_btn_cb(lv_event_t *e)
{
    (void)e;
    g_thermostat_config.state = (g_thermostat_config.state + 1) % 4;
    thermostat_save_settings();
}

void up_btn_cb(lv_event_t *e)
{
    (void)e;
    if (g_thermostat_config.target_temp < g_thermostat_config.max_temp) {
        g_thermostat_config.target_temp += 0.5f;
        thermostat_save_settings();
    }
}

void down_btn_cb(lv_event_t *e)
{
    (void)e;
    if (g_thermostat_config.target_temp > g_thermostat_config.min_temp) {
        g_thermostat_config.target_temp -= 0.5f;
        thermostat_save_settings();
    }
}

void settings_btn_cb(lv_event_t *e)
{
    (void)e;
    // TODO: Implement settings screen
    ESP_LOGI(TAG, "Settings button pressed");
}

// Task functions
void thermostat_task(void *pvParameters)
{
    (void)pvParameters;
    
    while (1) {
        // Control heating/cooling based on current state
        switch (g_thermostat_config.state) {
            case THERMOSTAT_OFF:
                gpio_set_level(HEATER_GPIO, 0);
                gpio_set_level(COOLER_GPIO, 0);
                gpio_set_level(LED_GPIO, 0);
                break;
            case THERMOSTAT_HEATING:
                thermostat_control_heating();
                break;
            case THERMOSTAT_COOLING:
                thermostat_control_cooling();
                break;
            case THERMOSTAT_AUTO:
                if (g_thermostat_config.auto_mode) {
                    thermostat_control_heating();
                } else {
                    thermostat_control_cooling();
                }
                break;
        }
        
        // Small delay
        vTaskDelay(pdMS_TO_TICKS(100));

        // Update UI
        thermostat_update_ui();
        
        // Small delay
        vTaskDelay(pdMS_TO_TICKS(100));

        // Main delay
        vTaskDelay(pdMS_TO_TICKS(800)); // Update every 1 second total
    }
}

void temperature_sensor_task(void *pvParameters)
{
    (void)pvParameters;
    
    while (1) {
        thermostat_update_temperature();
        vTaskDelay(pdMS_TO_TICKS(2000)); // Read temperature every 2 seconds
    }
}
