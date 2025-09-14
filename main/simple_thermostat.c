#include "simple_thermostat.h"
#include "esp_log.h"
#include "nvs.h"
#include <string.h>
#include <stdio.h>

static const char *TAG = "SIMPLE_THERMOSTAT";

// Global variables
simple_thermostat_config_t g_thermostat_config = {
    .target_temp = 22.0f,
    .current_temp = 20.0f,
    .hysteresis = 1.0f,
    .state = THERMOSTAT_OFF,
    .auto_mode = false,
    .min_temp = 10.0f,
    .max_temp = 35.0f
};

// Task handles
static TaskHandle_t thermostat_task_handle = NULL;
static TaskHandle_t temp_sensor_task_handle = NULL;

// ADC handles
static adc_oneshot_unit_handle_t adc1_handle;
static adc_cali_handle_t adc1_cali_handle = NULL;

void simple_thermostat_init(void)
{
    ESP_LOGI(TAG, "Initializing simple thermostat...");

    // Configure GPIO pins
    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << HEATER_GPIO) | (1ULL << COOLER_GPIO) | (1ULL << LED_GPIO),
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en = GPIO_PULLUP_DISABLE,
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
    simple_thermostat_load_settings();

    ESP_LOGI(TAG, "Simple thermostat initialized successfully");
}

void simple_thermostat_start(void)
{
    ESP_LOGI(TAG, "Starting simple thermostat tasks...");

    // Create thermostat control task on CPU 1
    xTaskCreatePinnedToCore(simple_thermostat_task, "simple_thermostat_task", 4096, NULL, 5, &thermostat_task_handle, 1);
    
    // Create temperature sensor task on CPU 1
    xTaskCreatePinnedToCore(simple_temp_sensor_task, "simple_temp_sensor_task", 2048, NULL, 4, &temp_sensor_task_handle, 1);

    ESP_LOGI(TAG, "Simple thermostat tasks started");
}

void simple_thermostat_stop(void)
{
    ESP_LOGI(TAG, "Stopping simple thermostat tasks...");

    if (thermostat_task_handle) {
        vTaskDelete(thermostat_task_handle);
        thermostat_task_handle = NULL;
    }

    if (temp_sensor_task_handle) {
        vTaskDelete(temp_sensor_task_handle);
        temp_sensor_task_handle = NULL;
    }

    ESP_LOGI(TAG, "Simple thermostat tasks stopped");
}

void simple_thermostat_update_temperature(void)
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

void simple_thermostat_control_heating(void)
{
    if (g_thermostat_config.current_temp < g_thermostat_config.target_temp - g_thermostat_config.hysteresis) {
        gpio_set_level(HEATER_GPIO, 1);
        gpio_set_level(LED_GPIO, 1);
    } else if (g_thermostat_config.current_temp > g_thermostat_config.target_temp + g_thermostat_config.hysteresis) {
        gpio_set_level(HEATER_GPIO, 0);
        gpio_set_level(LED_GPIO, 0);
    }
}

void simple_thermostat_control_cooling(void)
{
    if (g_thermostat_config.current_temp > g_thermostat_config.target_temp + g_thermostat_config.hysteresis) {
        gpio_set_level(COOLER_GPIO, 1);
        gpio_set_level(LED_GPIO, 1);
    } else if (g_thermostat_config.current_temp < g_thermostat_config.target_temp - g_thermostat_config.hysteresis) {
        gpio_set_level(COOLER_GPIO, 0);
        gpio_set_level(LED_GPIO, 0);
    }
}

void simple_thermostat_print_status(void)
{
    const char* state_str;
    switch (g_thermostat_config.state) {
        case THERMOSTAT_OFF: state_str = "OFF"; break;
        case THERMOSTAT_HEATING: state_str = "HEATING"; break;
        case THERMOSTAT_COOLING: state_str = "COOLING"; break;
        case THERMOSTAT_AUTO: state_str = "AUTO"; break;
        default: state_str = "UNKNOWN"; break;
    }
    
    ESP_LOGI(TAG, "Temp: %.1f°C | Target: %.1f°C | State: %s | Mode: %s", 
             g_thermostat_config.current_temp, 
             g_thermostat_config.target_temp, 
             state_str,
             g_thermostat_config.auto_mode ? "AUTO" : "MANUAL");
}

void simple_thermostat_save_settings(void)
{
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open("thermostat", NVS_READWRITE, &nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Error opening NVS handle: %s", esp_err_to_name(err));
        return;
    }

    nvs_set_u8(nvs_handle, "state", (uint8_t)g_thermostat_config.state);
    nvs_set_u8(nvs_handle, "auto_mode", g_thermostat_config.auto_mode ? 1 : 0);
    nvs_set_blob(nvs_handle, "target_temp", &g_thermostat_config.target_temp, sizeof(float));
    nvs_set_blob(nvs_handle, "hysteresis", &g_thermostat_config.hysteresis, sizeof(float));

    nvs_commit(nvs_handle);
    nvs_close(nvs_handle);
}

void simple_thermostat_load_settings(void)
{
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open("thermostat", NVS_READONLY, &nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Error opening NVS handle: %s", esp_err_to_name(err));
        return;
    }

    size_t required_size = sizeof(float);
    nvs_get_blob(nvs_handle, "target_temp", &g_thermostat_config.target_temp, &required_size);
    nvs_get_blob(nvs_handle, "hysteresis", &g_thermostat_config.hysteresis, &required_size);
    
    uint8_t state = 0;
    nvs_get_u8(nvs_handle, "state", &state);
    g_thermostat_config.state = (thermostat_state_t)state;
    
    uint8_t auto_mode = 0;
    nvs_get_u8(nvs_handle, "auto_mode", &auto_mode);
    g_thermostat_config.auto_mode = (auto_mode == 1);

    nvs_close(nvs_handle);
}

// Task functions
void simple_thermostat_task(void *pvParameters)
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
                simple_thermostat_control_heating();
                break;
            case THERMOSTAT_COOLING:
                simple_thermostat_control_cooling();
                break;
            case THERMOSTAT_AUTO:
                if (g_thermostat_config.auto_mode) {
                    simple_thermostat_control_heating();
                } else {
                    simple_thermostat_control_cooling();
                }
                break;
        }

        // Print status every 5 seconds
        static uint32_t last_print = 0;
        uint32_t now = xTaskGetTickCount() * portTICK_PERIOD_MS;
        if (now - last_print >= 5000) {
            simple_thermostat_print_status();
            last_print = now;
        }

        vTaskDelay(pdMS_TO_TICKS(1000)); // Update every second
    }
}

void simple_temp_sensor_task(void *pvParameters)
{
    (void)pvParameters;
    
    while (1) {
        simple_thermostat_update_temperature();
        vTaskDelay(pdMS_TO_TICKS(2000)); // Read temperature every 2 seconds
    }
}
