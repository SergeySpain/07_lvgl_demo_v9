#!/usr/bin/env python3
"""
ESP32 Examples Viewer and Runner
Утилита для просмотра и запуска примеров ESP32
"""

import os
import sys
import subprocess
import json
from pathlib import Path

# Путь к ESP-IDF
ESP_IDF_PATH = Path.home() / "esp" / "v5.5.1" / "esp-idf"
EXAMPLES_PATH = ESP_IDF_PATH / "examples"

# Цвета для вывода
class Colors:
    HEADER = '\033[95m'
    OKBLUE = '\033[94m'
    OKCYAN = '\033[96m'
    OKGREEN = '\033[92m'
    WARNING = '\033[93m'
    FAIL = '\033[91m'
    ENDC = '\033[0m'
    BOLD = '\033[1m'

def print_header(text):
    print(f"\n{Colors.HEADER}{Colors.BOLD}{'='*60}{Colors.ENDC}")
    print(f"{Colors.HEADER}{Colors.BOLD}{text:^60}{Colors.ENDC}")
    print(f"{Colors.HEADER}{Colors.BOLD}{'='*60}{Colors.ENDC}\n")

def print_category(category, examples):
    print(f"\n{Colors.OKBLUE}{Colors.BOLD}📁 {category.upper()}{Colors.ENDC}")
    print(f"{Colors.OKBLUE}{'─' * (len(category) + 3)}{Colors.ENDC}")
    
    for i, example in enumerate(examples, 1):
        print(f"  {Colors.OKGREEN}{i:2d}.{Colors.ENDC} {example}")

def get_examples_by_category():
    """Получить все примеры, сгруппированные по категориям"""
    categories = {}
    
    for category_dir in EXAMPLES_PATH.iterdir():
        if category_dir.is_dir() and not category_dir.name.startswith('.'):
            examples = []
            for example_dir in category_dir.iterdir():
                if example_dir.is_dir() and not example_dir.name.startswith('.'):
                    examples.append(example_dir.name)
            
            if examples:
                categories[category_dir.name] = sorted(examples)
    
    return categories

def show_example_info(category, example_name):
    """Показать информацию о конкретном примере"""
    example_path = EXAMPLES_PATH / category / example_name
    readme_path = example_path / "README.md"
    
    print_header(f"📋 {category}/{example_name}")
    
    if readme_path.exists():
        with open(readme_path, 'r', encoding='utf-8') as f:
            content = f.read()
            
        # Показать первые 20 строк README
        lines = content.split('\n')[:20]
        for line in lines:
            if line.strip():
                print(f"{Colors.OKCYAN}{line}{Colors.ENDC}")
        
        if len(content.split('\n')) > 20:
            print(f"\n{Colors.WARNING}... (показаны первые 20 строк, полный README в {readme_path}){Colors.ENDC}")
    else:
        print(f"{Colors.WARNING}README.md не найден для этого примера{Colors.ENDC}")
    
    # Показать структуру файлов
    print(f"\n{Colors.OKBLUE}📂 Структура файлов:{Colors.ENDC}")
    for item in example_path.iterdir():
        if item.is_file():
            print(f"  📄 {item.name}")
        elif item.is_dir() and item.name == "main":
            print(f"  📁 {item.name}/")
            for main_file in item.iterdir():
                if main_file.is_file():
                    print(f"    📄 {main_file.name}")

def run_example(category, example_name, port=None):
    """Запустить пример"""
    example_path = EXAMPLES_PATH / category / example_name
    
    if not example_path.exists():
        print(f"{Colors.FAIL}❌ Пример {category}/{example_name} не найден!{Colors.ENDC}")
        return
    
    print_header(f"🚀 Запуск примера {category}/{example_name}")
    
    # Переходим в директорию примера
    os.chdir(example_path)
    
    try:
        # Устанавливаем цель на ESP32-S3
        print(f"{Colors.OKBLUE}🔧 Установка цели на ESP32-S3...{Colors.ENDC}")
        subprocess.run(["idf.py", "set-target", "esp32s3"], check=True)
        
        # Собираем проект
        print(f"{Colors.OKBLUE}🔨 Сборка проекта...{Colors.ENDC}")
        subprocess.run(["idf.py", "build"], check=True)
        
        # Загружаем и запускаем мониторинг
        if port:
            print(f"{Colors.OKBLUE}📤 Загрузка на порт {port}...{Colors.ENDC}")
            subprocess.run(["idf.py", "-p", port, "flash", "monitor"], check=True)
        else:
            print(f"{Colors.OKBLUE}📤 Загрузка и мониторинг...{Colors.ENDC}")
            subprocess.run(["idf.py", "flash", "monitor"], check=True)
            
    except subprocess.CalledProcessError as e:
        print(f"{Colors.FAIL}❌ Ошибка при выполнении команды: {e}{Colors.ENDC}")
    except KeyboardInterrupt:
        print(f"\n{Colors.WARNING}⚠️  Операция прервана пользователем{Colors.ENDC}")
    finally:
        # Возвращаемся в исходную директорию
        os.chdir(Path(__file__).parent)

def list_available_ports():
    """Показать доступные порты"""
    try:
        result = subprocess.run(["ls", "/dev/cu.*"], capture_output=True, text=True, shell=True)
        if result.returncode == 0:
            ports = result.stdout.strip().split('\n')
            print(f"\n{Colors.OKBLUE}🔌 Доступные порты:{Colors.ENDC}")
            for port in ports:
                if port.strip():
                    print(f"  📡 {port}")
            return ports
    except:
        pass
    return []

def main():
    print_header("ESP32 Examples Viewer & Runner")
    
    # Проверяем ESP-IDF
    if not ESP_IDF_PATH.exists():
        print(f"{Colors.FAIL}❌ ESP-IDF не найден по пути: {ESP_IDF_PATH}{Colors.ENDC}")
        print(f"{Colors.WARNING}Убедитесь, что ESP-IDF установлен правильно{Colors.ENDC}")
        return
    
    # Настраиваем окружение ESP-IDF
    env = os.environ.copy()
    env['IDF_PATH'] = str(ESP_IDF_PATH)
    
    while True:
        print(f"\n{Colors.BOLD}Выберите действие:{Colors.ENDC}")
        print(f"  {Colors.OKGREEN}1.{Colors.ENDC} Показать все примеры по категориям")
        print(f"  {Colors.OKGREEN}2.{Colors.ENDC} Найти пример по названию")
        print(f"  {Colors.OKGREEN}3.{Colors.ENDC} Показать информацию об примере")
        print(f"  {Colors.OKGREEN}4.{Colors.ENDC} Запустить пример")
        print(f"  {Colors.OKGREEN}5.{Colors.ENDC} Показать доступные порты")
        print(f"  {Colors.OKGREEN}0.{Colors.ENDC} Выход")
        
        choice = input(f"\n{Colors.OKCYAN}Введите номер (0-5): {Colors.ENDC}").strip()
        
        if choice == "0":
            print(f"{Colors.OKGREEN}👋 До свидания!{Colors.ENDC}")
            break
        elif choice == "1":
            categories = get_examples_by_category()
            print_header("📚 Все примеры ESP32")
            for category, examples in categories.items():
                print_category(category, examples)
        elif choice == "2":
            search_term = input(f"{Colors.OKCYAN}Введите название для поиска: {Colors.ENDC}").strip().lower()
            categories = get_examples_by_category()
            found = []
            for category, examples in categories.items():
                for example in examples:
                    if search_term in example.lower() or search_term in category.lower():
                        found.append((category, example))
            
            if found:
                print_header(f"🔍 Результаты поиска: '{search_term}'")
                for category, example in found:
                    print(f"  {Colors.OKGREEN}•{Colors.ENDC} {category}/{example}")
            else:
                print(f"{Colors.WARNING}❌ Ничего не найдено для '{search_term}'{Colors.ENDC}")
        elif choice == "3":
            category = input(f"{Colors.OKCYAN}Введите категорию: {Colors.ENDC}").strip()
            example = input(f"{Colors.OKCYAN}Введите название примера: {Colors.ENDC}").strip()
            show_example_info(category, example)
        elif choice == "4":
            category = input(f"{Colors.OKCYAN}Введите категорию: {Colors.ENDC}").strip()
            example = input(f"{Colors.OKCYAN}Введите название примера: {Colors.ENDC}").strip()
            port = input(f"{Colors.OKCYAN}Введите порт (или Enter для автопоиска): {Colors.ENDC}").strip()
            if not port:
                ports = list_available_ports()
                if ports:
                    port = ports[0]  # Используем первый найденный порт
                    print(f"{Colors.OKBLUE}Используется порт: {port}{Colors.ENDC}")
            run_example(category, example, port)
        elif choice == "5":
            list_available_ports()
        else:
            print(f"{Colors.FAIL}❌ Неверный выбор. Попробуйте снова.{Colors.ENDC}")

if __name__ == "__main__":
    main()

