# ESP32 Examples Guide - Полное руководство по примерам

## 🚀 Быстрый старт

### Использование скриптов

1. **Интерактивный просмотр:**
   ```bash
   python3 esp_examples_viewer.py
   ```

2. **Быстрый просмотр из командной строки:**
   ```bash
   ./quick_examples.sh list [категория]
   ./quick_examples.sh info <категория> <пример>
   ./quick_examples.sh run <категория> <пример> [порт]
   ```

## 📚 Категории примеров

### 🔰 get-started - Для начинающих
- **blink** - Мигание светодиода (GPIO или адресная лента)
- **hello_world** - Простой пример "Hello World"

### 🔌 peripherals - Периферийные устройства
- **adc** - Аналого-цифровой преобразователь
- **camera** - Работа с камерой
- **dac** - Цифро-аналоговый преобразователь
- **gpio** - Управление GPIO
- **i2c** - Интерфейс I2C
- **i2s** - Интерфейс I2S (аудио)
- **lcd** - Работа с LCD дисплеями
- **ledc** - ШИМ для светодиодов
- **mcpwm** - Моторный ШИМ
- **rmt** - Удаленный контроль
- **spi_master** - SPI мастер
- **spi_slave** - SPI слейв
- **touch_sensor** - Сенсорные датчики
- **uart** - Последовательный интерфейс
- **usb** - USB интерфейс

### 📶 wifi - Wi-Fi функции
- **getting_started** - Основы Wi-Fi
- **scan** - Сканирование сетей
- **softap_sta** - Точка доступа + клиент
- **smart_config** - Умная настройка
- **wifi_enterprise** - Корпоративные сети
- **espnow** - ESP-NOW протокол
- **iperf** - Тестирование производительности

### 🌐 protocols - Сетевые протоколы
- **http_client** - HTTP клиент
- **http_server** - HTTP сервер
- **https_request** - HTTPS запросы
- **mqtt** - MQTT протокол
- **sntp** - Синхронизация времени
- **sockets** - Сокеты
- **modbus** - Modbus протокол

### 🔵 bluetooth - Bluetooth
- **ble_get_started** - Основы BLE
- **bluedroid** - Классический Bluetooth и BLE
- **esp_ble_mesh** - BLE Mesh сети
- **esp_hid_device** - HID устройства
- **esp_hid_host** - HID хост

### 💾 storage - Хранилище данных
- **fatfs** - Файловая система FAT
- **littlefs** - Файловая система LittleFS
- **nvs** - NVS (Non-Volatile Storage)
- **spiffs** - SPIFFS файловая система
- **sd_card** - SD карта
- **partition_api** - API разделов

### 🔒 security - Безопасность
- **flash_encryption** - Шифрование флеш памяти
- **nvs_encryption_hmac** - Шифрование NVS
- **security_features_app** - Функции безопасности

### ⚡ system - Системные функции
- **freertos** - FreeRTOS задачи
- **deep_sleep** - Глубокий сон
- **light_sleep** - Легкий сон
- **ota** - Обновление по воздуху
- **ulp** - Ultra Low Power процессор
- **esp_timer** - Таймеры
- **pthread** - POSIX потоки

## 🛠️ Как запустить пример

### 1. Выбор примера
```bash
# Показать все категории
./quick_examples.sh list

# Показать примеры в категории
./quick_examples.sh list peripherals

# Информация об примере
./quick_examples.sh info get-started blink
```

### 2. Запуск примера
```bash
# Запуск с автопоиском порта
./quick_examples.sh run get-started blink

# Запуск с указанием порта
./quick_examples.sh run get-started blink /dev/cu.usbmodem14601
```

### 3. Ручной запуск
```bash
# Переход в директорию примера
cd ~/esp/v5.5.1/esp-idf/examples/get-started/blink

# Настройка ESP-IDF
source ~/esp/v5.5.1/esp-idf/export.sh

# Установка цели
idf.py set-target esp32s3

# Сборка
idf.py build

# Загрузка и мониторинг
idf.py -p /dev/cu.usbmodem14601 flash monitor
```

## 🎯 Популярные примеры для начала

### 1. **get-started/blink** - Мигание светодиода
- Изучение GPIO
- Работа с таймерами
- Базовые концепции ESP32

### 2. **peripherals/gpio** - Управление GPIO
- Входы и выходы
- Прерывания
- Подтягивающие резисторы

### 3. **wifi/getting_started** - Wi-Fi подключение
- Подключение к Wi-Fi
- Получение IP адреса
- Базовая сетевая функциональность

### 4. **protocols/http_client** - HTTP клиент
- HTTP запросы
- Работа с API
- JSON обработка

### 5. **peripherals/lcd** - LCD дисплеи
- Инициализация дисплея
- Вывод текста и графики
- Работа с цветами

## 🔧 Настройка окружения

### Установка ESP-IDF
```bash
# Скачивание ESP-IDF
cd ~/esp
wget https://github.com/espressif/esp-idf/releases/download/v5.5.1/esp-idf-v5.5.1.zip
unzip esp-idf-v5.5.1.zip
mv esp-idf-v5.5.1 v5.5.1

# Настройка окружения
cd ~/esp/v5.5.1/esp-idf
./install.sh esp32s3
```

### Настройка для ESP32-S3
```bash
# В каждом примере
idf.py set-target esp32s3
idf.py menuconfig  # Опционально для настройки
```

## 📱 Примеры для LCD дисплеев

### Основные примеры:
- **peripherals/lcd** - Базовые LCD функции
- **peripherals/camera** - Камера + дисплей
- **peripherals/jpeg** - JPEG декодирование

### LVGL примеры (в вашем проекте):
- Ваш текущий проект уже использует LVGL
- Можно изучить примеры в `managed_components/lvgl__lvgl/`

## 🚨 Устранение неполадок

### Проблемы с портом:
```bash
# Проверить доступные порты
ls /dev/cu.*

# На macOS обычно:
# /dev/cu.usbmodemXXXX - ESP32
# /dev/cu.SLAB_USBtoUART - старые платы
```

### Проблемы с правами:
```bash
# Добавить пользователя в группу dialout
sudo usermod -a -G dialout $USER
# Перезайти в систему
```

### Проблемы с памятью:
```bash
# Очистить сборку
idf.py fullclean

# Пересобрать
idf.py build
```

## 📖 Дополнительные ресурсы

- [ESP-IDF Programming Guide](https://docs.espressif.com/projects/esp-idf/en/latest/)
- [ESP32-S3 Datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf)
- [LVGL Documentation](https://docs.lvgl.io/)
- [Waveshare ESP32-S3-LCD-4](https://www.waveshare.com/esp32-s3-lcd-4.htm)

## 🎉 Заключение

Этот набор примеров покрывает практически все возможности ESP32-S3. Начните с простых примеров в `get-started`, затем переходите к `peripherals` для изучения конкретных функций, и используйте `protocols` для сетевых приложений.

Удачной разработки! 🚀

