#ifndef THERMOSTAT_H
#define THERMOSTAT_H

#include "lvgl.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_task_wdt.h"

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
} thermostat_config_t;

// UI elements
typedef struct {
    lv_obj_t *main_screen;
    lv_obj_t *temp_label;
    lv_obj_t *target_temp_label;
    lv_obj_t *state_label;
    lv_obj_t *temp_slider;
    lv_obj_t *mode_btn;
    lv_obj_t *up_btn;
    lv_obj_t *down_btn;
    lv_obj_t *settings_btn;
} thermostat_ui_t;

// Function declarations
void thermostat_init(void);
void thermostat_start(void);
void thermostat_stop(void);
void thermostat_create_ui(void);
void thermostat_update_temperature(void);
void thermostat_update_ui(void);
void thermostat_control_heating(void);
void thermostat_control_cooling(void);
void thermostat_save_settings(void);
void thermostat_load_settings(void);

// UI callback functions
void temp_slider_cb(lv_event_t *e);
void mode_btn_cb(lv_event_t *e);
void up_btn_cb(lv_event_t *e);
void down_btn_cb(lv_event_t *e);
void settings_btn_cb(lv_event_t *e);

// Task functions
void thermostat_task(void *pvParameters);
void temperature_sensor_task(void *pvParameters);

// Global variables
extern thermostat_config_t g_thermostat_config;
extern thermostat_ui_t g_thermostat_ui;

#endif // THERMOSTAT_H
