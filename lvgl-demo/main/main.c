/*
 * LVGL Demo Project
 * Демонстрация различных функций и виджетов LVGL
 */

#include "nvs_flash.h"
#include "esp_log.h"
#include "esp_err.h"
#include "lvgl.h"
#include "bsp/esp-bsp.h"
#include "bsp/display.h"

static const char *TAG = "LVGL_DEMO";

// Конфигурация LVGL порта
#define LVGL_PORT_INIT_CONFIG() \
    {                           \
        .task_priority = 4,     \
        .task_stack = 6144,     \
        .task_affinity = -1,    \
        .task_max_sleep_ms = 500, \
        .timer_period_ms = 5,   \
    }

// Глобальные переменные
static lv_disp_t *display = NULL;
static lv_obj_t *tabview = NULL;
static int demo_page = 0;

// Прототипы функций
static lv_disp_t *display_lcd_init(void);
static void create_main_interface(void);
static void create_buttons_demo(void);
static void create_widgets_demo(void);
static void create_animations_demo(void);
static void create_charts_demo(void);
static void create_lists_demo(void);
static void create_forms_demo(void);
static void create_indicators_demo(void);
static void create_images_demo(void);
static void create_advanced_demo(void);

// Обработчики событий
static void tab_changed_event_cb(lv_event_t *e);
static void next_demo_btn_event_cb(lv_event_t *e);
static void prev_demo_btn_event_cb(lv_event_t *e);
static void slider_event_cb(lv_event_t *e);
static void switch_event_cb(lv_event_t *e);
static void btn_event_cb(lv_event_t *e);
static void list_event_cb(lv_event_t *e);

void app_main(void)
{
    ESP_LOGI(TAG, "Starting LVGL Demo Application");

    // Инициализация NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Инициализация LVGL порта
    lvgl_port_cfg_t lvgl_port_cfg = LVGL_PORT_INIT_CONFIG();
    ESP_ERROR_CHECK(lvgl_port_init(&lvgl_port_cfg));

    // Инициализация дисплея
    display = display_lcd_init();
    if (display == NULL) {
        ESP_LOGE(TAG, "Failed to initialize display");
        return;
    }

    // Блокировка дисплея для создания интерфейса
    bsp_display_lock(0);

    // Создание основного интерфейса
    create_main_interface();

    // Разблокировка дисплея
    bsp_display_unlock();

    ESP_LOGI(TAG, "LVGL Demo Application started successfully");
}

static lv_disp_t *display_lcd_init(void)
{
    esp_lcd_panel_io_handle_t io_handle = NULL;
    esp_lcd_panel_handle_t panel_handle = NULL;

    bsp_display_config_t disp_config = { 0 };
    ESP_ERROR_CHECK(bsp_display_new(&disp_config, &panel_handle, &io_handle));

    uint32_t buffer_size = 0;
#if CONFIG_BSP_DISPLAY_LVGL_AVOID_TEAR
    buffer_size = BSP_LCD_H_RES * BSP_LCD_V_RES;
#else
    buffer_size = BSP_LCD_H_RES * LVGL_BUFFER_HEIGHT;
#endif

    const lvgl_port_display_cfg_t disp_cfg = {
        .io_handle = io_handle,
        .panel_handle = panel_handle,
        .buffer_size = buffer_size,
        .hres = BSP_LCD_H_RES,
        .vres = BSP_LCD_V_RES,
        .monochrome = false,
#if LVGL_VERSION_MAJOR >= 9
        .color_format = LV_COLOR_FORMAT_RGB565,
#endif
        .rotation = {
            .swap_xy = false,
            .mirror_x = false,
            .mirror_y = false,
        },
        .flags = {
            .sw_rotate = true,
            .buff_dma = false,
#if CONFIG_BSP_DISPLAY_LVGL_PSRAM
            .buff_spiram = false,
#endif
#if CONFIG_BSP_DISPLAY_LVGL_FULL_REFRESH
            .full_refresh = 1,
#elif CONFIG_BSP_DISPLAY_LVGL_DIRECT_MODE
            .direct_mode = 1,
#endif
#if LVGL_VERSION_MAJOR >= 9
            .swap_bytes = false,
#endif
        }
    };

    const lvgl_port_display_rgb_cfg_t rgb_cfg = {
        .flags = {
#if CONFIG_BSP_LCD_RGB_BOUNCE_BUFFER_MODE
            .bb_mode = 1,
#else
            .bb_mode = 0,
#endif
#if CONFIG_BSP_DISPLAY_LVGL_AVOID_TEAR
            .avoid_tearing = true,
#else
            .avoid_tearing = false,
#endif
        }
    };

    return lvgl_port_add_disp_rgb(&disp_cfg, &rgb_cfg);
}

static void create_main_interface(void)
{
    // Создание главного экрана
    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x001122), 0);

    // Создание TabView для навигации между демо
    tabview = lv_tabview_create(scr);
    lv_obj_set_size(tabview, LV_PCT(100), LV_PCT(100));
    lv_obj_align(tabview, LV_ALIGN_TOP_MID, 0, 0);

    // Добавление вкладок
    lv_tabview_add_tab(tabview, "Buttons");
    lv_tabview_add_tab(tabview, "Widgets");
    lv_tabview_add_tab(tabview, "Animations");
    lv_tabview_add_tab(tabview, "Charts");
    lv_tabview_add_tab(tabview, "Lists");
    lv_tabview_add_tab(tabview, "Forms");
    lv_tabview_add_tab(tabview, "Indicators");
    lv_tabview_add_tab(tabview, "Images");
    lv_tabview_add_tab(tabview, "Advanced");

    // Обработчик смены вкладок
    lv_obj_add_event_cb(tabview, tab_changed_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

    // Создание демо для каждой вкладки
    create_buttons_demo();
    create_widgets_demo();
    create_animations_demo();
    create_charts_demo();
    create_lists_demo();
    create_forms_demo();
    create_indicators_demo();
    create_images_demo();
    create_advanced_demo();
}

static void create_buttons_demo(void)
{
    lv_obj_t *tab = lv_tabview_get_content(tabview);
    
    // Заголовок
    lv_obj_t *title = lv_label_create(tab);
    lv_label_set_text(title, "Buttons Demo");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    // Обычная кнопка
    lv_obj_t *btn1 = lv_btn_create(tab);
    lv_obj_set_size(btn1, 120, 50);
    lv_obj_align(btn1, LV_ALIGN_TOP_LEFT, 20, 60);
    lv_obj_t *label1 = lv_label_create(btn1);
    lv_label_set_text(label1, "Button");
    lv_obj_center(label1);
    lv_obj_add_event_cb(btn1, btn_event_cb, LV_EVENT_CLICKED, NULL);

    // Кнопка с иконкой
    lv_obj_t *btn2 = lv_btn_create(tab);
    lv_obj_set_size(btn2, 120, 50);
    lv_obj_align(btn2, LV_ALIGN_TOP_MID, 0, 60);
    lv_obj_t *label2 = lv_label_create(btn2);
    lv_label_set_text(label2, LV_SYMBOL_HOME " Home");
    lv_obj_center(label2);
    lv_obj_add_event_cb(btn2, btn_event_cb, LV_EVENT_CLICKED, NULL);

    // Переключатель
    lv_obj_t *switch1 = lv_switch_create(tab);
    lv_obj_align(switch1, LV_ALIGN_TOP_RIGHT, -20, 60);
    lv_obj_add_event_cb(switch1, switch_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

    // Слайдер
    lv_obj_t *slider = lv_slider_create(tab);
    lv_obj_set_width(slider, 200);
    lv_obj_align(slider, LV_ALIGN_TOP_MID, 0, 130);
    lv_slider_set_range(slider, 0, 100);
    lv_slider_set_value(slider, 50, LV_ANIM_OFF);
    lv_obj_add_event_cb(slider, slider_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

    // Метка для слайдера
    lv_obj_t *slider_label = lv_label_create(tab);
    lv_label_set_text(slider_label, "Value: 50");
    lv_obj_align(slider_label, LV_ALIGN_TOP_MID, 0, 160);
}

static void create_widgets_demo(void)
{
    lv_obj_t *tab = lv_tabview_get_content(tabview);
    
    // Заголовок
    lv_obj_t *title = lv_label_create(tab);
    lv_label_set_text(title, "Widgets Demo");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    // Календарь
    lv_obj_t *calendar = lv_calendar_create(tab);
    lv_obj_set_size(calendar, 200, 200);
    lv_obj_align(calendar, LV_ALIGN_TOP_LEFT, 20, 50);
    lv_calendar_set_today_date(calendar, 2024, 1, 15);

    // Спинбокс
    lv_obj_t *spinbox = lv_spinbox_create(tab);
    lv_obj_align(spinbox, LV_ALIGN_TOP_RIGHT, -20, 50);
    lv_spinbox_set_range(spinbox, -1000, 1000);
    lv_spinbox_set_digit_format(spinbox, 4, 0);
    lv_spinbox_set_value(spinbox, 123);

    // Прогресс бар
    lv_obj_t *bar = lv_bar_create(tab);
    lv_obj_set_size(bar, 200, 20);
    lv_obj_align(bar, LV_ALIGN_TOP_MID, 0, 270);
    lv_bar_set_value(bar, 70, LV_ANIM_OFF);

    // Метка прогресса
    lv_obj_t *bar_label = lv_label_create(tab);
    lv_label_set_text(bar_label, "Progress: 70%");
    lv_obj_align(bar_label, LV_ALIGN_TOP_MID, 0, 300);
}

static void create_animations_demo(void)
{
    lv_obj_t *tab = lv_tabview_get_content(tabview);
    
    // Заголовок
    lv_obj_t *title = lv_label_create(tab);
    lv_label_set_text(title, "Animations Demo");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    // Анимированный объект
    lv_obj_t *anim_obj = lv_obj_create(tab);
    lv_obj_set_size(anim_obj, 100, 100);
    lv_obj_set_style_bg_color(anim_obj, lv_color_hex(0xFF6B6B), 0);
    lv_obj_align(anim_obj, LV_ALIGN_CENTER, 0, 0);

    // Анимация изменения размера
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, anim_obj);
    lv_anim_set_values(&a, 50, 150);
    lv_anim_set_time(&a, 2000);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_width);
    lv_anim_set_playback_time(&a, 2000);
    lv_anim_start(&a);

    // Кнопка для запуска анимации
    lv_obj_t *btn = lv_btn_create(tab);
    lv_obj_set_size(btn, 120, 40);
    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_t *btn_label = lv_label_create(btn);
    lv_label_set_text(btn_label, "Animate");
    lv_obj_center(btn_label);
}

static void create_charts_demo(void)
{
    lv_obj_t *tab = lv_tabview_get_content(tabview);
    
    // Заголовок
    lv_obj_t *title = lv_label_create(tab);
    lv_label_set_text(title, "Charts Demo");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    // Линейный график
    lv_obj_t *chart = lv_chart_create(tab);
    lv_obj_set_size(chart, 300, 200);
    lv_obj_align(chart, LV_ALIGN_CENTER, 0, 0);
    lv_chart_set_type(chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(chart, 10);
    lv_chart_set_range(chart, LV_CHART_AXIS_PRIMARY_Y, 0, 100);

    // Добавление данных
    lv_chart_series_t *ser1 = lv_chart_add_series(chart, lv_color_hex(0xFF6B6B), LV_CHART_AXIS_PRIMARY_Y);
    lv_chart_set_next_value(chart, ser1, 10);
    lv_chart_set_next_value(chart, ser1, 20);
    lv_chart_set_next_value(chart, ser1, 30);
    lv_chart_set_next_value(chart, ser1, 40);
    lv_chart_set_next_value(chart, ser1, 50);
    lv_chart_set_next_value(chart, ser1, 60);
    lv_chart_set_next_value(chart, ser1, 70);
    lv_chart_set_next_value(chart, ser1, 80);
    lv_chart_set_next_value(chart, ser1, 90);
    lv_chart_set_next_value(chart, ser1, 100);
}

static void create_lists_demo(void)
{
    lv_obj_t *tab = lv_tabview_get_content(tabview);
    
    // Заголовок
    lv_obj_t *title = lv_label_create(tab);
    lv_label_set_text(title, "Lists Demo");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    // Список
    lv_obj_t *list = lv_list_create(tab);
    lv_obj_set_size(list, 300, 200);
    lv_obj_align(list, LV_ALIGN_CENTER, 0, 0);

    // Добавление элементов списка
    lv_list_add_btn(list, LV_SYMBOL_FILE, "File 1");
    lv_list_add_btn(list, LV_SYMBOL_DIRECTORY, "Folder 1");
    lv_list_add_btn(list, LV_SYMBOL_EDIT, "Edit");
    lv_list_add_btn(list, LV_SYMBOL_SAVE, "Save");
    lv_list_add_btn(list, LV_SYMBOL_DOWNLOAD, "Download");
    lv_list_add_btn(list, LV_SYMBOL_UPLOAD, "Upload");
    lv_list_add_btn(list, LV_SYMBOL_TRASH, "Delete");
    lv_list_add_btn(list, LV_SYMBOL_SETTINGS, "Settings");

    // Обработчик событий списка
    lv_obj_add_event_cb(list, list_event_cb, LV_EVENT_CLICKED, NULL);
}

static void create_forms_demo(void)
{
    lv_obj_t *tab = lv_tabview_get_content(tabview);
    
    // Заголовок
    lv_obj_t *title = lv_label_create(tab);
    lv_label_set_text(title, "Forms Demo");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    // Текстовое поле
    lv_obj_t *ta = lv_textarea_create(tab);
    lv_obj_set_size(ta, 300, 100);
    lv_obj_align(ta, LV_ALIGN_TOP_MID, 0, 50);
    lv_textarea_set_placeholder_text(ta, "Enter text here...");

    // Выпадающий список
    lv_obj_t *dropdown = lv_dropdown_create(tab);
    lv_obj_align(dropdown, LV_ALIGN_TOP_MID, 0, 170);
    lv_dropdown_set_options(dropdown, "Option 1\nOption 2\nOption 3\nOption 4");
    lv_dropdown_set_selected(dropdown, 0);

    // Чекбокс
    lv_obj_t *cb = lv_checkbox_create(tab);
    lv_obj_align(cb, LV_ALIGN_TOP_MID, 0, 220);
    lv_checkbox_set_text(cb, "Check this option");

    // Простые кнопки вместо радиокнопок
    lv_obj_t *btn1 = lv_btn_create(tab);
    lv_obj_set_size(btn1, 100, 30);
    lv_obj_align(btn1, LV_ALIGN_TOP_MID, -50, 270);
    lv_obj_t *btn1_label = lv_label_create(btn1);
    lv_label_set_text(btn1_label, "Option 1");
    lv_obj_center(btn1_label);

    lv_obj_t *btn2 = lv_btn_create(tab);
    lv_obj_set_size(btn2, 100, 30);
    lv_obj_align(btn2, LV_ALIGN_TOP_MID, 50, 270);
    lv_obj_t *btn2_label = lv_label_create(btn2);
    lv_label_set_text(btn2_label, "Option 2");
    lv_obj_center(btn2_label);
}

static void create_indicators_demo(void)
{
    lv_obj_t *tab = lv_tabview_get_content(tabview);
    
    // Заголовок
    lv_obj_t *title = lv_label_create(tab);
    lv_label_set_text(title, "Indicators Demo");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    // LED индикатор
    lv_obj_t *led = lv_led_create(tab);
    lv_obj_align(led, LV_ALIGN_TOP_LEFT, 50, 60);
    lv_led_set_color(led, lv_color_hex(0xFF0000));
    lv_led_on(led);

    // Спиннер
    lv_obj_t *spinner = lv_spinner_create(tab);
    lv_obj_align(spinner, LV_ALIGN_TOP_MID, 0, 60);
    lv_obj_set_size(spinner, 50, 50);

    // Arc (дуга)
    lv_obj_t *arc = lv_arc_create(tab);
    lv_obj_set_size(arc, 100, 100);
    lv_obj_align(arc, LV_ALIGN_TOP_RIGHT, -50, 60);
    lv_arc_set_bg_angles(arc, 0, 360);
    lv_arc_set_angles(arc, 270, 270 + 120);
    lv_arc_set_value(arc, 40);

    // Метка для arc
    lv_obj_t *arc_label = lv_label_create(tab);
    lv_label_set_text(arc_label, "40%");
    lv_obj_align(arc_label, LV_ALIGN_TOP_RIGHT, -50, 170);
}

static void create_images_demo(void)
{
    lv_obj_t *tab = lv_tabview_get_content(tabview);
    
    // Заголовок
    lv_obj_t *title = lv_label_create(tab);
    lv_label_set_text(title, "Images Demo");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    // Простое изображение (цветной прямоугольник)
    lv_obj_t *img = lv_img_create(tab);
    lv_obj_set_size(img, 100, 100);
    lv_obj_align(img, LV_ALIGN_TOP_LEFT, 50, 60);
    lv_obj_set_style_bg_color(img, lv_color_hex(0x4ECDC4), 0);
    lv_obj_set_style_bg_opa(img, LV_OPA_COVER, 0);

    // Простой прямоугольник вместо canvas
    lv_obj_t *rect = lv_obj_create(tab);
    lv_obj_set_size(rect, 150, 100);
    lv_obj_align(rect, LV_ALIGN_TOP_RIGHT, -50, 60);
    lv_obj_set_style_bg_color(rect, lv_color_hex(0xFF6B6B), 0);
    lv_obj_set_style_border_width(rect, 2, 0);
    lv_obj_set_style_border_color(rect, lv_color_hex(0x000000), 0);
}

static void create_advanced_demo(void)
{
    lv_obj_t *tab = lv_tabview_get_content(tabview);
    
    // Заголовок
    lv_obj_t *title = lv_label_create(tab);
    lv_label_set_text(title, "Advanced Demo");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    // Flex контейнер
    lv_obj_t *cont = lv_obj_create(tab);
    lv_obj_set_size(cont, 300, 200);
    lv_obj_align(cont, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    // Добавление элементов в flex контейнер
    for (int i = 0; i < 6; i++) {
        lv_obj_t *btn = lv_btn_create(cont);
        lv_obj_set_size(btn, 80, 40);
        lv_obj_t *label = lv_label_create(btn);
        lv_snprintf(lv_label_get_text(label), 10, "Btn %d", i + 1);
    }

    // Кнопки навигации
    lv_obj_t *prev_btn = lv_btn_create(tab);
    lv_obj_set_size(prev_btn, 80, 40);
    lv_obj_align(prev_btn, LV_ALIGN_BOTTOM_LEFT, 20, -20);
    lv_obj_t *prev_label = lv_label_create(prev_btn);
    lv_label_set_text(prev_label, "Prev");
    lv_obj_add_event_cb(prev_btn, prev_demo_btn_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *next_btn = lv_btn_create(tab);
    lv_obj_set_size(next_btn, 80, 40);
    lv_obj_align(next_btn, LV_ALIGN_BOTTOM_RIGHT, -20, -20);
    lv_obj_t *next_label = lv_label_create(next_btn);
    lv_label_set_text(next_label, "Next");
    lv_obj_add_event_cb(next_btn, next_demo_btn_event_cb, LV_EVENT_CLICKED, NULL);
}

// Обработчики событий
static void tab_changed_event_cb(lv_event_t *e)
{
    lv_obj_t *tabview = lv_event_get_target(e);
    uint32_t active_id = lv_tabview_get_tab_act(tabview);
    ESP_LOGI(TAG, "Tab changed to: %lu", active_id);
}

static void next_demo_btn_event_cb(lv_event_t *e)
{
    demo_page = (demo_page + 1) % 9;
    lv_tabview_set_act(tabview, demo_page, LV_ANIM_ON);
}

static void prev_demo_btn_event_cb(lv_event_t *e)
{
    demo_page = (demo_page - 1 + 9) % 9;
    lv_tabview_set_act(tabview, demo_page, LV_ANIM_ON);
}

static void slider_event_cb(lv_event_t *e)
{
    lv_obj_t *slider = lv_event_get_target(e);
    int32_t value = lv_slider_get_value(slider);
    
    // Обновление метки
    lv_obj_t *label = lv_obj_get_child(lv_obj_get_parent(slider), 4);
    lv_label_set_text_fmt(label, "Value: %d", (int)value);
}

static void switch_event_cb(lv_event_t *e)
{
    lv_obj_t *sw = lv_event_get_target(e);
    bool state = lv_obj_has_state(sw, LV_STATE_CHECKED);
    ESP_LOGI(TAG, "Switch state: %s", state ? "ON" : "OFF");
}

static void btn_event_cb(lv_event_t *e)
{
    lv_obj_t *btn = lv_event_get_target(e);
    ESP_LOGI(TAG, "Button clicked");
    
    // Простая анимация кнопки
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, btn);
    lv_anim_set_values(&a, 100, 120);
    lv_anim_set_time(&a, 200);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_width);
    lv_anim_set_playback_time(&a, 200);
    lv_anim_start(&a);
}

static void list_event_cb(lv_event_t *e)
{
    lv_obj_t *list = lv_event_get_target(e);
    lv_obj_t *btn = lv_event_get_target(e);
    const char *txt = lv_list_get_btn_text(list, btn);
    ESP_LOGI(TAG, "List item clicked: %s", txt);
}