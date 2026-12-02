# Header OS 
<img width="564" height="492" alt="bird_no_background" src="https://github.com/user-attachments/assets/79eea649-9399-4cd4-9509-9039395a4d29" />


**Header OS** — это экспериментальная операционная система и оболочка, разработанная для работы на Android через Termux. Проект является частью экосистемы **Tetris445**.
-   **Язык h-lang**: В разработке собственный эзотерический язык программирования и компилятор.

## 🛠️ Установка и запуск

<img width="564" height="492" alt="bird_no_background" src="https://github.com/user-attachments/assets/79eea649-9399-4cd4-9509-9039395a4d29" />


1.  Установите [Termux](https://f-droid.org/packages/com.termux/) из F-Droid.
2.  Клонируйте репозиторий:
```bash
    git clone https://github.com/Tetris445/header-os.git
    cd header-os
```
3.  Соберите систему:
```bash
    gcc -o header *.c -lm
```
4.  Запустите:
```bash
    ./header
```

## 📂 Структура проекта

-   `shell.c` — Ядро оболочки и парсер команд.
-   `colorize.py` — Скрипт для цветного вывода ошибок внешних программ.
-   `kernel.h` — Заголовочные файлы ядра и драйверов.
-   `bird_no_background.png` — Официальный логотип системы.

## 🔮 Планы развития

-   [ ] Полноценная поддержка файловой системы.
-   [ ] Компилятор для языка **h-lang**.
-   [ ] Графический интерфейс (GUI) на базе дисплейного драйвера.
-   [ ] Сетевой стек и поддержка TCP/IP.

---
*Разработано с любовью к системному программированию и эзотерическим языкам.*
