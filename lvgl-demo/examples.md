# LVGL Examples Code Snippets

Этот файл содержит примеры кода для различных виджетов LVGL, используемых в демо-проекте.

## Основные виджеты

### Кнопки

```c
// Обычная кнопка
lv_obj_t *btn = lv_btn_create(parent);
lv_obj_set_size(btn, 120, 50);
lv_obj_align(btn, LV_ALIGN_CENTER, 0, 0);

// Метка на кнопке
lv_obj_t *label = lv_label_create(btn);
lv_label_set_text(label, "Click me");
lv_obj_center(label);

// Обработчик событий
lv_obj_add_event_cb(btn, btn_event_cb, LV_EVENT_CLICKED, NULL);
```

### Переключатели

```c
// Создание переключателя
lv_obj_t *sw = lv_switch_create(parent);
lv_obj_align(sw, LV_ALIGN_CENTER, 0, 0);

// Обработчик событий
lv_obj_add_event_cb(sw, switch_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

// Проверка состояния
bool state = lv_obj_has_state(sw, LV_STATE_CHECKED);
```

### Слайдеры

```c
// Создание слайдера
lv_obj_t *slider = lv_slider_create(parent);
lv_obj_set_width(slider, 200);
lv_obj_align(slider, LV_ALIGN_CENTER, 0, 0);
lv_slider_set_range(slider, 0, 100);
lv_slider_set_value(slider, 50, LV_ANIM_OFF);

// Обработчик событий
lv_obj_add_event_cb(slider, slider_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

// Получение значения
int32_t value = lv_slider_get_value(slider);
```

## Контейнеры и макеты

### TabView

```c
// Создание TabView
lv_obj_t *tabview = lv_tabview_create(parent);
lv_obj_set_size(tabview, LV_PCT(100), LV_PCT(100));

// Добавление вкладок
lv_obj_t *tab1 = lv_tabview_add_tab(tabview, "Tab 1");
lv_obj_t *tab2 = lv_tabview_add_tab(tabview, "Tab 2");

// Обработчик смены вкладок
lv_obj_add_event_cb(tabview, tab_changed_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
```

### Flex контейнер

```c
// Создание flex контейнера
lv_obj_t *cont = lv_obj_create(parent);
lv_obj_set_size(cont, 300, 200);
lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_ROW_WRAP);
lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

// Добавление элементов
for (int i = 0; i < 6; i++) {
    lv_obj_t *btn = lv_btn_create(cont);
    lv_obj_set_size(btn, 80, 40);
}
```

## Формы и ввод данных

### Текстовое поле

```c
// Создание текстового поля
lv_obj_t *ta = lv_textarea_create(parent);
lv_obj_set_size(ta, 300, 100);
lv_textarea_set_placeholder_text(ta, "Enter text here...");

// Получение текста
const char *text = lv_textarea_get_text(ta);
```

### Выпадающий список

```c
// Создание выпадающего списка
lv_obj_t *dropdown = lv_dropdown_create(parent);
lv_dropdown_set_options(dropdown, "Option 1\nOption 2\nOption 3");
lv_dropdown_set_selected(dropdown, 0);

// Получение выбранного элемента
uint16_t selected = lv_dropdown_get_selected(dropdown);
```

### Чекбоксы

```c
// Создание чекбокса
lv_obj_t *cb = lv_checkbox_create(parent);
lv_checkbox_set_text(cb, "Check this option");

// Проверка состояния
bool checked = lv_obj_has_state(cb, LV_STATE_CHECKED);
```

## Индикаторы

### Прогресс-бар

```c
// Создание прогресс-бара
lv_obj_t *bar = lv_bar_create(parent);
lv_obj_set_size(bar, 200, 20);
lv_bar_set_value(bar, 70, LV_ANIM_OFF);

// Анимированное изменение значения
lv_bar_set_value(bar, 100, LV_ANIM_ON);
```

### LED индикатор

```c
// Создание LED
lv_obj_t *led = lv_led_create(parent);
lv_led_set_color(led, lv_color_hex(0xFF0000));
lv_led_on(led);  // Включить
lv_led_off(led); // Выключить
```

### Спиннер

```c
// Создание спиннера
lv_obj_t *spinner = lv_spinner_create(parent, 1000, 90);
lv_obj_set_size(spinner, 50, 50);
```

## Графики и диаграммы

### Линейный график

```c
// Создание графика
lv_obj_t *chart = lv_chart_create(parent);
lv_obj_set_size(chart, 300, 200);
lv_chart_set_type(chart, LV_CHART_TYPE_LINE);
lv_chart_set_point_count(chart, 10);

// Добавление серии данных
lv_chart_series_t *ser1 = lv_chart_add_series(chart, lv_color_hex(0xFF6B6B), LV_CHART_AXIS_PRIMARY_Y);

// Добавление данных
lv_chart_set_next_value(chart, ser1, 10);
lv_chart_set_next_value(chart, ser1, 20);
```

## Списки

### Список с элементами

```c
// Создание списка
lv_obj_t *list = lv_list_create(parent);
lv_obj_set_size(list, 300, 200);

// Добавление элементов
lv_list_add_btn(list, LV_SYMBOL_FILE, "File 1");
lv_list_add_btn(list, LV_SYMBOL_DIRECTORY, "Folder 1");
lv_list_add_btn(list, LV_SYMBOL_EDIT, "Edit");

// Обработчик событий
lv_obj_add_event_cb(list, list_event_cb, LV_EVENT_CLICKED, NULL);
```

## Анимации

### Простая анимация

```c
// Создание анимации
lv_anim_t a;
lv_anim_init(&a);
lv_anim_set_var(&a, obj);
lv_anim_set_values(&a, 0, 100);
lv_anim_set_time(&a, 1000);
lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_width);
lv_anim_start(&a);
```

### Анимация с повторением

```c
// Анимация с бесконечным повторением
lv_anim_t a;
lv_anim_init(&a);
lv_anim_set_var(&a, obj);
lv_anim_set_values(&a, 0, 3600);
lv_anim_set_time(&a, 5000);
lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_angle);
lv_anim_start(&a);
```

## Стилизация

### Установка цвета фона

```c
// Установка цвета фона
lv_obj_set_style_bg_color(obj, lv_color_hex(0xFF6B6B), 0);
lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
```

### Установка шрифта

```c
// Установка шрифта
lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, 0);
```

### Установка границ

```c
// Установка границ
lv_obj_set_style_border_width(obj, 2, 0);
lv_obj_set_style_border_color(obj, lv_color_hex(0x000000), 0);
```

## Обработчики событий

### Базовый обработчик

```c
static void event_cb(lv_event_t *e)
{
    lv_obj_t *obj = lv_event_get_target(e);
    lv_event_code_t code = lv_event_get_code(e);
    
    switch(code) {
        case LV_EVENT_CLICKED:
            ESP_LOGI(TAG, "Object clicked");
            break;
        case LV_EVENT_VALUE_CHANGED:
            ESP_LOGI(TAG, "Value changed");
            break;
        default:
            break;
    }
}
```

### Обработчик с данными

```c
static void event_cb_with_data(lv_event_t *e)
{
    lv_obj_t *obj = lv_event_get_target(e);
    void *user_data = lv_event_get_user_data(e);
    
    // Использование пользовательских данных
    int *value = (int*)user_data;
    ESP_LOGI(TAG, "Value: %d", *value);
}
```

## Полезные функции

### Выравнивание объектов

```c
// Выравнивание по центру
lv_obj_align(obj, LV_ALIGN_CENTER, 0, 0);

// Выравнивание с отступом
lv_obj_align(obj, LV_ALIGN_TOP_MID, 0, 20);

// Выравнивание относительно другого объекта
lv_obj_align_to(obj, parent, LV_ALIGN_CENTER, 0, 0);
```

### Управление видимостью

```c
// Скрыть объект
lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);

// Показать объект
lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);

// Удалить объект
lv_obj_del(obj);
```

### Работа с группами

```c
// Создание группы
lv_group_t *group = lv_group_create();

// Добавление объектов в группу
lv_group_add_obj(group, btn1);
lv_group_add_obj(group, btn2);

// Установка группы для индикатора
lv_indev_set_group(indev, group);
```

Эти примеры показывают основные возможности LVGL и могут быть использованы как основа для создания собственных интерфейсов.


