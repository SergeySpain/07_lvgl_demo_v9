#!/bin/bash

# LVGL Demo Build and Flash Script
# Скрипт для сборки и загрузки проекта LVGL Demo

echo "=== LVGL Demo Build and Flash Script ==="
echo ""

# Проверка наличия ESP-IDF
if [ -z "$IDF_PATH" ]; then
    echo "Ошибка: ESP-IDF не найден. Убедитесь, что ESP-IDF установлен и настроен."
    echo "Выполните: . $HOME/esp/esp-idf/export.sh"
    exit 1
fi

echo "ESP-IDF найден: $IDF_PATH"
echo ""

# Установка цели
echo "Установка цели: esp32s3"
idf.py set-target esp32s3

if [ $? -ne 0 ]; then
    echo "Ошибка при установке цели"
    exit 1
fi

echo ""

# Сборка проекта
echo "Сборка проекта..."
idf.py build

if [ $? -ne 0 ]; then
    echo "Ошибка при сборке проекта"
    exit 1
fi

echo ""
echo "Сборка завершена успешно!"
echo ""

# Запрос на загрузку
read -p "Загрузить на устройство? (y/n): " -n 1 -r
echo ""

if [[ $REPLY =~ ^[Yy]$ ]]; then
    echo "Загрузка на устройство..."
    idf.py flash monitor
else
    echo "Загрузка отменена"
    echo "Для загрузки выполните: idf.py flash monitor"
fi

echo ""
echo "=== Готово ==="


