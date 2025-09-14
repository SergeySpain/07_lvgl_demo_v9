#ifndef SIMPLE_THERMOSTAT_H
#define SIMPLE_THERMOSTAT_H

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"

// GPIO definitions
#define HEATER_GPIO GPIO_NUM_2
#define COOLER_GPIO GPIO_NUM_3
#define LED_GPIO GPIO_NUM_4

// ADC definitions for temperature sensor
#define TEMP_SENSOR_ADC_CHANNEL ADC_CHANNEL_0
#define TEMP_SENSOR_GPIO GPIO_NUM_1

// Temperature sensor calibration (adjust based on your sensor)
#define TEMP_OFFSET 0.0f
#define TEMP_SCALE 0.1f

// Thermostat states
typedef enum {
    THERMOSTAT_OFF,
    THERMOSTAT_HEATING,
    THERMOSTAT_COOLING,
    THERMOSTAT_AUTO
} thermostat_state_t;

// Thermostat configuration
typedef struct {
    float target_temp;
    float current_temp;
    float hysteresis;
    thermostat_state_t state;
    bool auto_mode;
    float min_temp;
    float max_temp;
} simple_thermostat_config_t;

// Function declarations
void simple_thermostat_init(void);
void simple_thermostat_start(void);
void simple_thermostat_stop(void);
void simple_thermostat_update_temperature(void);
void simple_thermostat_control_heating(void);
void simple_thermostat_control_cooling(void);
void simple_thermostat_print_status(void);
void simple_thermostat_save_settings(void);
void simple_thermostat_load_settings(void);

// Task functions
void simple_thermostat_task(void *pvParameters);
void simple_temp_sensor_task(void *pvParameters);

#endif // SIMPLE_THERMOSTAT_H
