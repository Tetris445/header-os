import subprocess
import sys
import re

# ANSI коды цветов
RED = '\033[91m'      # Ярко-красный для ошибок
MAGENTA = '\033[95m'  # Фиолетовый для стека
LIME = '\033[92m'     # Лайм для указателей ^^^
WHITE = '\033[97m'    # Белый для кода
RESET = '\033[0m'

try:
    # Запускаем команду и ловим вывод
    result = subprocess.run(sys.argv[1:], capture_output=True, text=True)
    output = result.stdout + result.stderr

    for line in output.split('\n'):
        # 1. Ошибки -> Красный
        if 'Error:' in line or 'error:' in line:
            print(f"{RED}{line}{RESET}")
        # 2. Стек вызовов (at ...) -> Фиолетовый
        elif line.strip().startswith('at '):
            print(f"{MAGENTA}{line}{RESET}")
        # 3. Указатели ^^^ -> Лайм
        elif re.match(r'^\s*\^+', line):
            print(f"{LIME}{line}{RESET}")
        # 4. Строки кода (если есть отступ и буквы) -> Белый
        elif re.match(r'^\s+[a-zA-Z]', line):
            print(f"{WHITE}{line}{RESET}")
        # 5. Всё остальное -> как есть
        else:
            print(line)

except Exception as e:
    print(f"{RED}Ошибка запуска: {e}{RESET}")
