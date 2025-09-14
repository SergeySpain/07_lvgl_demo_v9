#!/bin/bash

# ESP32 Quick Examples Viewer
# Быстрый просмотр примеров ESP32

ESP_IDF_PATH="$HOME/esp/v5.5.1/esp-idf"
EXAMPLES_PATH="$ESP_IDF_PATH/examples"

# Цвета
RED='\033[0;31m'
GREEN='\033[0;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
NC='\033[0m' # No Color

echo -e "${BLUE}========================================${NC}"
echo -e "${BLUE}    ESP32 Examples Quick Viewer${NC}"
echo -e "${BLUE}========================================${NC}"

# Функция для показа примеров по категории
show_category() {
    local category=$1
    echo -e "\n${CYAN}📁 $category${NC}"
    echo -e "${CYAN}────────────────────────────────${NC}"
    
    if [ -d "$EXAMPLES_PATH/$category" ]; then
        ls -1 "$EXAMPLES_PATH/$category" | grep -v "README.md" | nl -w2 -s'. '
    else
        echo -e "${RED}Категория не найдена${NC}"
    fi
}

# Функция для показа информации об примере
show_example_info() {
    local category=$1
    local example=$2
    local example_path="$EXAMPLES_PATH/$category/$example"
    
    echo -e "\n${GREEN}📋 $category/$example${NC}"
    echo -e "${GREEN}════════════════════════════════${NC}"
    
    if [ -d "$example_path" ]; then
        if [ -f "$example_path/README.md" ]; then
            echo -e "${YELLOW}Описание:${NC}"
            head -20 "$example_path/README.md" | sed 's/^/  /'
            echo ""
        fi
        
        echo -e "${YELLOW}Файлы:${NC}"
        find "$example_path" -name "*.c" -o -name "*.h" -o -name "CMakeLists.txt" | head -10 | sed 's/^/  📄 /'
    else
        echo -e "${RED}Пример не найден${NC}"
    fi
}

# Функция для запуска примера
run_example() {
    local category=$1
    local example=$2
    local port=$3
    local example_path="$EXAMPLES_PATH/$category/$example"
    
    if [ ! -d "$example_path" ]; then
        echo -e "${RED}❌ Пример $category/$example не найден!${NC}"
        return 1
    fi
    
    echo -e "\n${GREEN}🚀 Запуск примера $category/$example${NC}"
    echo -e "${GREEN}════════════════════════════════${NC}"
    
    cd "$example_path"
    
    # Настройка ESP-IDF
    source "$ESP_IDF_PATH/export.sh" > /dev/null 2>&1
    
    # Установка цели
    echo -e "${BLUE}🔧 Установка цели на ESP32-S3...${NC}"
    idf.py set-target esp32s3
    
    # Сборка
    echo -e "${BLUE}🔨 Сборка проекта...${NC}"
    idf.py build
    
    # Загрузка и мониторинг
    if [ -n "$port" ]; then
        echo -e "${BLUE}📤 Загрузка на порт $port...${NC}"
        idf.py -p "$port" flash monitor
    else
        echo -e "${BLUE}📤 Загрузка и мониторинг...${NC}"
        idf.py flash monitor
    fi
}

# Основное меню
case "$1" in
    "list")
        if [ -n "$2" ]; then
            show_category "$2"
        else
            echo -e "${YELLOW}Доступные категории:${NC}"
            ls -1 "$EXAMPLES_PATH" | grep -v "README.md" | nl -w2 -s'. '
        fi
        ;;
    "info")
        if [ -n "$2" ] && [ -n "$3" ]; then
            show_example_info "$2" "$3"
        else
            echo -e "${RED}Использование: $0 info <категория> <пример>${NC}"
        fi
        ;;
    "run")
        if [ -n "$2" ] && [ -n "$3" ]; then
            run_example "$2" "$3" "$4"
        else
            echo -e "${RED}Использование: $0 run <категория> <пример> [порт]${NC}"
        fi
        ;;
    "ports")
        echo -e "${YELLOW}Доступные порты:${NC}"
        ls /dev/cu.* 2>/dev/null | sed 's/^/  📡 /'
        ;;
    *)
        echo -e "${YELLOW}Использование:${NC}"
        echo -e "  $0 list [категория]           - Показать примеры"
        echo -e "  $0 info <категория> <пример>  - Информация об примере"
        echo -e "  $0 run <категория> <пример> [порт] - Запустить пример"
        echo -e "  $0 ports                      - Показать порты"
        echo ""
        echo -e "${YELLOW}Примеры:${NC}"
        echo -e "  $0 list get-started"
        echo -e "  $0 info get-started blink"
        echo -e "  $0 run get-started blink /dev/cu.usbmodem14601"
        ;;
esac

