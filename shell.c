#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/utsname.h>
#include "kernel.h"
#include "drivers.h"
char *lang = "rus"; // Язык интерфейса (rus/eng)

#define MAX_CMD_LEN 512
#define C_DARK_RED   "\033[31m"
#define C_BRIGHT_RED "\033[1;31m"
#define C_YELLOW     "\033[1;33m"
#define C_GREEN      "\033[1;32m"
#define C_CYAN       "\033[1;36m"
#define C_BG_RED     "\033[41m"
#define C_WHITE      "\033[1;37m"
#define C_GRAY       "\033[90m"
#define C_RESET      "\033[0m"

int check_cap(unsigned long cap) {
    if (current_user.is_root) return 1;
    if (current_user.capabilities & cap) return 1;
    printf(C_BRIGHT_RED "[PERMISSION DENIED] Недостаточно прав\n" C_RESET);
    return 0;
}

// --- ФАЙЛОВЫЕ КОМАНДЫ ---
void cmd_rm(const char *f) {
    if (!f) { printf(C_BRIGHT_RED "Использование: rm <файл>\n" C_RESET); return; }
    if (remove(f) == 0) printf(C_GREEN "Удалено: '%s'\n" C_RESET, f);
    else printf(C_BRIGHT_RED "Ошибка удаления '%s'\n" C_RESET, f);
}
void cmd_mv(const char *src, const char *dst) {
    if (!src || !dst) { printf(C_BRIGHT_RED "Использование: mv <откуда> <куда>\n" C_RESET); return; }
    if (rename(src, dst) == 0) printf(C_GREEN "Переименовано: '%s' -> '%s'\n" C_RESET, src, dst);
    else printf(C_BRIGHT_RED "Ошибка перемещения\n" C_RESET);
}
void cmd_cp(const char *src, const char *dst) {
    if (!src || !dst) { printf(C_BRIGHT_RED "Использование: cp <откуда> <куда>\n" C_RESET); return; }
    FILE *in = fopen(src, "rb");
    if (!in) { printf(C_BRIGHT_RED "Файл '%s' не найден\n" C_RESET, src); return; }
    FILE *out = fopen(dst, "wb");
    if (!out) { fclose(in); printf(C_BRIGHT_RED "Не удалось создать '%s'\n" C_RESET, dst); return; }
    char buf[4096]; size_t n;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) fwrite(buf, 1, n, out);
    fclose(in); fclose(out);
    printf(C_GREEN "Скопировано: '%s' -> '%s'\n" C_RESET, src, dst);
}
void cmd_mkdir(const char *d) {
    if (!d) { printf(C_BRIGHT_RED "Использование: mkdir <папка>\n" C_RESET); return; }
    if (mkdir(d, 0755) == 0) printf(C_GREEN "Папка '%s' создана\n" C_RESET, d);
    else printf(C_BRIGHT_RED "Ошибка создания папки\n" C_RESET);
}
void cmd_pwd() {
    char cwd[512];
    if (getcwd(cwd, sizeof(cwd))) printf("Текущая директория: %s\n", cwd);
}

// --- ЗАПУСК ПРИЛОЖЕНИЙ ---
void cmd_domen(const char *app_name) {
    if (!app_name) { printf(C_BRIGHT_RED "Использование: domen <имя>\n" C_RESET); return; }
    const char *home = getenv("HOME"); if (!home) home = ".";
    char temp_file[512]; snprintf(temp_file, sizeof(temp_file), "%s/.h_pkg", home);
    char search_cmd[600];
    snprintf(search_cmd, sizeof(search_cmd), "pm list packages | grep -i '%s' | head -n 1 | cut -d':' -f2 > %s 2>/dev/null", app_name, temp_file);
    system(search_cmd);
    FILE *f = fopen(temp_file, "r");
    char package_name[256]; memset(package_name, 0, sizeof(package_name));
    if (f) {
        if (fgets(package_name, sizeof(package_name), f)) {
            size_t len = strlen(package_name);
            if (len > 0 && package_name[len-1] == '\n') package_name[len-1] = '\0';
        }
        fclose(f);
    }
    remove(temp_file);
    if (strlen(package_name) > 3) {
        printf(C_GREEN "[OK] Запуск %s (%s)...\n" C_RESET, app_name, package_name);
        char launch_cmd[600];
        snprintf(launch_cmd, sizeof(launch_cmd), "am start -a android.intent.action.MAIN -c android.intent.category.LAUNCHER -n $(cmd package resolve-activity --brief %s | tail -n 1) >/dev/null 2>&1 &", package_name);
        system(launch_cmd);
    } else {
        printf(C_BRIGHT_RED "[ERROR] Приложение '%s' не найдено.\n" C_RESET, app_name);
    }
}

// --- РЕПОЗИТОРИИ И ПАКЕТЫ ---
void cmd_repo(const char *action, const char *url) {
    if (!check_cap(4)) return;
    if (!action) { printf(C_BRIGHT_RED "Использование: repo <add|list|update>\n" C_RESET); return; }
    if (strcmp(action, "add") == 0) {
        if (!url) { printf(C_BRIGHT_RED "Укажите URL репозитория\n" C_RESET); return; }
        printf(C_CYAN "[REPO] Добавление источника: %s\n" C_RESET, url);
        char cmd[512];
        snprintf(cmd, sizeof(cmd), "echo 'deb %s stable main' >> $PREFIX/etc/apt/sources.list.d/header_custom.list", url);
        system(cmd);
        system("pkg update -y > /dev/null 2>&1");
        printf(C_GREEN "[REPO] Репозиторий добавлен!\n" C_RESET);
    } else if (strcmp(action, "list") == 0) {
        printf(C_WHITE "Подключенные репозитории:\n" C_RESET);
        system("cat $PREFIX/etc/apt/sources.list $PREFIX/etc/apt/sources.list.d/*.list 2>/dev/null | grep '^deb'");
    } else if (strcmp(action, "update") == 0) {
        printf(C_CYAN "[REPO] Обновление списков пакетов...\n" C_RESET);
        system("pkg update -y");
    }
}

void cmd_pkg_real(const char *a, const char *n) {
    if (!a) { printf(C_BRIGHT_RED "Usage: pkg <install|remove|update|upgrade|list>\n" C_RESET); return; }
    char sys_cmd[512];
    if (strcmp(a, "install") == 0) {
        if (!n) { printf(C_BRIGHT_RED "Укажите имя пакета\n" C_RESET); return; }
        if (!check_cap(4)) return;
        printf(C_CYAN "[PKG] Установка '%s'...\n" C_RESET, n);
        snprintf(sys_cmd, sizeof(sys_cmd), "pkg install -y %s", n);
        system(sys_cmd);
    } else if (strcmp(a, "remove") == 0) {
        if (!n) { printf(C_BRIGHT_RED "Укажите имя пакета\n" C_RESET); return; }
        if (!check_cap(4)) return;
        snprintf(sys_cmd, sizeof(sys_cmd), "pkg uninstall -y %s", n);
        system(sys_cmd);
    } else if (strcmp(a, "update") == 0) {
        if (!check_cap(4)) return;
        system("pkg update -y");
    } else if (strcmp(a, "upgrade") == 0) {
        if (!check_cap(4)) return;
        system("pkg upgrade -y");
    } else if (strcmp(a, "list") == 0) {
        printf(C_WHITE "Установленные пакеты (первые 20):\n" C_RESET);
        system("pkg list-installed | head -n 20");
    }
}

void cmd_sysinfo() {
    printf(C_BRIGHT_RED "=== SYSTEM INFORMATION ===\n" C_RESET);
    printf(C_CYAN "OS Kernel   : " C_WHITE "Header OS v%s\n" C_RESET, KERNEL_VERSION);
    printf(C_CYAN "Host System : " C_WHITE "Android/Termux\n" C_RESET);
    printf(C_CYAN "User        : " C_WHITE "%s (UID:%d)\n" C_RESET, current_user.username, current_user.uid);
    printf(C_CYAN "Uptime      : " C_WHITE "%ld sec\n" C_RESET, time(NULL) - kernel_state.boot_time);
    printf(C_CYAN "Network     : " C_WHITE "%s (%s)\n" C_RESET, net_ifaces[1].ip, net_ifaces[1].up ? "UP" : "DOWN");
    printf(C_CYAN "Packages    : ");
    system("pkg list-installed | wc -l | tr -d '\\n'");
    printf(" installed\n" C_RESET);
}

// --- СИСТЕМНЫЕ УТИЛИТЫ ---
void cmd_uptime_util() {
    time_t now = time(NULL);
    long up = now - kernel_state.boot_time;
    int days = up / 86400;
    int hours = (up % 86400) / 3600;
    int mins = (up % 3600) / 60;
    printf(" up %d day(s), %d:%02d,  1 user,  load average: 0.00, 0.01, 0.05\n", days, hours, mins);
}

void cmd_which(const char *prog) {
    if (!prog) { printf(C_BRIGHT_RED "Использование: which <программа>\n" C_RESET); return; }
    const char *builtins[] = {"help", "ls", "cat", "pwd", "mkdir", "rm", "mv", "cp", 
                              "su", "exit", "panic", "clear", "date", "version", "whoami", 
                              "groups", "adduser", "ps", "service", "pkg", "repo", "ifconfig", 
                              "ping", "google", "g", "domen", "d", "bash", "sh", "sysinfo", 
                              "uptime", "which", "who", "uname", NULL};
    for (int i = 0; builtins[i] != NULL; i++) {
        if (strcmp(prog, builtins[i]) == 0) {
            printf("%s: shell builtin\n", prog);
            return;
        }
    }
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "which %s 2>/dev/null", prog);
    FILE *f = popen(cmd, "r");
    if (f) {
        char path[512];
        if (fgets(path, sizeof(path), f)) {
            path[strcspn(path, "\n")] = 0;
            printf("%s\n", path);
        } else {
            printf(C_BRIGHT_RED "%s not found\n" C_RESET, prog);
        }
        pclose(f);
    }
}

void cmd_who() {
    printf("USER     TTY      FROM             LOGIN@   IDLE   JCPU   PCPU WHAT\n");
    printf("%-9s%-9s%-17s%-9s%-7s%-7s%-7s%s\n", 
           current_user.username, "pts/0", "localhost", "now", "0.00s", "0.00s", "0.00s", "header-shell");
}

void cmd_uname(const char *flag) {
    struct utsname u;
    uname(&u);
    if (!flag || strcmp(flag, "-a") == 0) {
        printf("%s %s %s %s %s\n", u.sysname, u.nodename, u.release, u.version, u.machine);
    } else if (strcmp(flag, "-s") == 0) printf("%s\n", u.sysname);
    else if (strcmp(flag, "-r") == 0) printf("%s\n", u.release);
    else if (strcmp(flag, "-m") == 0) printf("%s\n", u.machine);
}

// --- ИНТЕРФЕЙС ---
void print_boot_screen() {
    printf("\n");
    printf(C_BRIGHT_RED "  _   _           _         \n");
    printf(" | | | | __ _  __| | ___    \n");
    printf(" | |_| |/ _` |/ _` |/ _ \\   \n");
    printf(" |  _  | (_| | (_| | (_) |  \n");
    printf(" |_| |_|\\__,_|\\__,_|\\___/   \n");
    printf(C_RESET "\n");
    printf(C_BG_RED C_WHITE " ЗАГРУЗКА СИСТЕМЫ HEADER OS v%s " C_RESET "\n", KERNEL_VERSION);
    printf(C_DARK_RED "--------------------------------------------------\n");
    printf(C_WHITE " Пользователь : " C_CYAN "%s (UID:%d GID:%d)\n" C_RESET, current_user.username, current_user.uid, current_user.gid);
    time_t now = time(NULL);
    printf(C_WHITE " Uptime       : " C_CYAN "%ld сек\n" C_RESET, now - kernel_state.boot_time);
    printf(C_WHITE " Сеть         : " C_CYAN "%s (%s)\n" C_RESET, net_ifaces[1].ip, net_ifaces[1].up ? "UP" : "DOWN");
    printf(C_DARK_RED "--------------------------------------------------\n");
    printf(C_GRAY " Введите 'help' для списка команд.\n\n");
}

// !!! ИСПРАВЛЕННАЯ ФУНКЦИЯ HELP !!!
void print_help() {
        if (strcmp(lang, "eng") == 0) {
        printf(C_BRIGHT_RED "=== AVAILABLE COMMANDS ===\n" C_RESET);
        printf("%s  help/sysinfo    %s- help and system info\n", C_CYAN, C_RESET);
        printf("%s  whoami/su       %s- users and root\n", C_CYAN, C_RESET);
        printf("%s  pkg/repo        %s- packages and repos\n", C_GREEN, C_RESET);
        printf("%s  google/domen    %s- internet and apps\n", C_CYAN, C_RESET);
        printf("%s  bash/sh         %s- system terminal\n", C_CYAN, C_RESET);
        printf("%s  ls/cat/touch/rm %s- file operations\n", C_YELLOW, C_RESET);
        printf("%s  mv/cp/mkdir/pwd %s- file management\n", C_YELLOW, C_RESET);
        printf("%s  ps/service      %s- processes and services\n", C_CYAN, C_RESET);
        printf("%s  ifconfig/ping   %s- network\n", C_CYAN, C_RESET);
        printf("%s  uptime/which/who%s- system utilities\n", C_CYAN, C_RESET);
        printf("%s  panic           %s- root/cap only\n", C_BRIGHT_RED, C_RESET);
        printf("%s  hide/show       %s- toggle username visibility\n", C_CYAN, C_RESET);
        printf("%s  vim/edit        %s- code editor (Vim)\n", C_CYAN, C_RESET);
        printf("%s  settings/set    %s- open settings folder\n", C_CYAN, C_RESET);
        printf("%s  exit            %s- end session\n\n", C_WHITE, C_RESET);
        return;
    }
    
printf(C_BRIGHT_RED "=== ДОСТУПНЫЕ КОМАНДЫ ===\n" C_RESET);
    printf("%s  help/sysinfo    %s- справка и инфо о системе\n", C_CYAN, C_RESET);
    printf("%s  whoami/su       %s- пользователи и root\n", C_CYAN, C_RESET);
    printf("%s  pkg/repo        %s- пакеты и репозитории\n", C_GREEN, C_RESET);
    printf("%s  google/domen    %s- интернет и приложения\n", C_CYAN, C_RESET);
    printf("%s  bash/sh         %s- системный терминал\n", C_CYAN, C_RESET);
    printf("%s  ls/cat/touch/rm %s- работа с файлами\n", C_YELLOW, C_RESET);
    printf("%s  mv/cp/mkdir/pwd %s- управление файлами\n", C_YELLOW, C_RESET);
    printf("%s  ps/service      %s- процессы и службы\n", C_CYAN, C_RESET);
    printf("%s  ifconfig/ping   %s- сеть\n", C_CYAN, C_RESET);
    printf("%s  uptime/which/who%s- системные утилиты\n", C_CYAN, C_RESET);
    printf("%s  hide/show       %s- скрыть/показать имя пользователя\n", C_CYAN, C_RESET);
    printf("%s  vim/edit        %s- редактор кода (Vim)\n", C_CYAN, C_RESET);
    printf("%s  panic           %s- только root/cap\n", C_BRIGHT_RED, C_RESET);
    printf("%s  exit            %s- завершить сессию\n\n", C_WHITE, C_RESET);
}

void cmd_whoami() { 
    printf("user: %s\nuid: %d\ngid: %d\nroot: %s\ncaps: 0x%lx\n", 
           current_user.username, current_user.uid, current_user.gid, 
           current_user.is_root ? "yes" : "no", current_user.capabilities); 
}
void cmd_adduser(const char *n) { 
    if (!check_cap(1)) return; 
    if (!n) { printf(C_BRIGHT_RED "Использование: adduser <name>\n" C_RESET); return; } 
    printf(C_GREEN "[OK] User '%s' created\n" C_RESET, n); 
}
void cmd_groups_list() { 
    printf("Groups:\n"); 
    for (int i = 0; i < group_count; i++) 
        printf("  %d: %s\n", groups[i].gid, groups[i].name); 
}

void cmd_ps() {
    printf(C_WHITE "PID\tNAME\t\tSTATUS\t\tUPTIME\n" C_RESET);
    printf("------------------------------------------------------\n");
    for (int i = 0; i < proc_count; i++) 
        printf("%d\t%-16s%-16s%ld sec\n", processes[i].pid, processes[i].name, 
               processes[i].status, time(NULL) - processes[i].start_time);
}

void cmd_service(const char *a, const char *n) {
    if (!a || !n) { printf(C_BRIGHT_RED "Usage: service <start|stop|status> <name>\n" C_RESET); return; }
    for (int i = 0; i < service_count; i++) {
        if (strcmp(services[i].name, n) == 0) {
            if (strcmp(a, "start") == 0) { 
                if (!check_cap(2)) return;
                services[i].running = 1; services[i].pid = 200 + i;
                printf(C_GREEN "[OK] Service '%s' started (PID: %d)\n" C_RESET, n, services[i].pid);
                if (proc_count < MAX_PROCS) {
                    processes[proc_count].pid = services[i].pid;
                    strcpy(processes[proc_count].name, n);
                    strcpy(processes[proc_count].status, "RUNNING");
                    processes[proc_count].start_time = time(NULL);
                    proc_count++;
                }
            } else if (strcmp(a, "stop") == 0) {
                services[i].running = 0;
                printf(C_YELLOW "[OK] Service '%s' stopped\n" C_RESET, n);
            } else if (strcmp(a, "status") == 0) {
                printf("Service '%s': %s (PID: %d)\n", n, services[i].running ? "RUNNING" : "STOPPED", services[i].pid);
            }
            return;
        }
    }
    printf(C_BRIGHT_RED "[ERROR] Service '%s' not found\n" C_RESET, n);
}

void cmd_ifconfig() {
    printf(C_WHITE "Interface  IP Address      MAC Address        Status\n" C_RESET);
    printf("---------------------------------------------------------------\n");
    for (int i = 0; i < 2; i++) 
        printf(C_CYAN "%-10s %-16s %-18s %s\n" C_RESET, 
               net_ifaces[i].iface, net_ifaces[i].ip, net_ifaces[i].mac, 
               net_ifaces[i].up ? "UP" : "DOWN");
}

void cmd_ping(const char *h) {
    if (!h) { printf(C_BRIGHT_RED "Usage: ping <host>\n" C_RESET); return; }
    printf("PING %s (192.168.1.1): 56 data bytes\n", h);
    for (int i = 0; i < 4; i++) { 
        usleep(200000 + rand() % 300000); 
        printf("64 bytes from 192.168.1.1: icmp_seq=%d ttl=64 time=%d ms\n", i + 1, 10 + rand() % 50); 
    }
    printf("\n--- %s ping statistics ---\n4 packets transmitted, 4 received, 0%% packet loss\n", h);
}

void cmd_ls() {
    DIR *dir = opendir(".");
    if (!dir) { printf(C_BRIGHT_RED "Ошибка opendir\n" C_RESET); return; }
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
        char p[512]; snprintf(p, sizeof(p), "./%s", entry->d_name);
        struct stat st; stat(p, &st);
        printf(S_ISDIR(st.st_mode) ? C_CYAN "%s/\n" C_RESET : "%s\n", entry->d_name);
    }
    closedir(dir);
}

void cmd_cat(const char *f) {
    FILE *fp = fopen(f, "r");
    if (!fp) { printf(C_BRIGHT_RED "Файл '%s' не найден\n" C_RESET, f); return; }
    char l[1024]; while (fgets(l, sizeof(l), fp)) printf("%s", l);
    fclose(fp);
}

void cmd_touch(const char *f) {
    FILE *fp = fopen(f, "a");
    if (!fp) { printf(C_BRIGHT_RED "Ошибка создания '%s'\n" C_RESET, f); return; }
    fclose(fp);
    printf(C_GREEN "Файл '%s' создан\n" C_RESET, f);
}

// Флаг скрытия имени пользователя
int is_hidden = 0;
// lang moved to top


void run_shell() {
    char input[MAX_CMD_LEN], *saveptr;
    print_boot_screen();
    
    while (kernel_is_running()) {
        // --- ОБНОВЛЕНИЕ ПУТИ ДЛЯ ПРОМПТА ---
        char cwd[256]; 
        if (!getcwd(cwd, sizeof(cwd))) strcpy(cwd, "?");
        
        // Преобразуем полный путь в ~ если мы в домашней папке
        const char *home_env = getenv("HOME");
        if (home_env && strncmp(cwd, home_env, strlen(home_env)) == 0) {
            const char *sub = cwd + strlen(home_env);
            if (*sub == '\0') strcpy(cwd, "~");
            else snprintf(cwd, sizeof(cwd), "~%s", sub);
        char *home = getenv("HOME");
        if (home && strncmp(cwd, home, strlen(home)) == 0) strcpy(cwd, "~");
        else { char *ls = strrchr(cwd, '/'); if (ls) strcpy(cwd, ls + 1); }
        
        const char *sym = current_user.is_root ? "#" : "$";
        if (is_hidden) {
            printf(C_GREEN "%s" C_RESET " " C_YELLOW "%s " C_RESET, cwd, sym);
        } else {
            printf(C_CYAN "%s" C_GREEN "@header" C_RESET ":" C_YELLOW "%s" C_RESET " ",
                   current_user.username, cwd);
        printf(current_user.is_root ? C_BRIGHT_RED "# " C_RESET : C_BRIGHT_RED "$ " C_RESET);
        }
        
        if (!fgets(input, sizeof(input), stdin)) break;
        input[strcspn(input, "\n")] = '\0';
        if (!strlen(input)) continue;
        
        // УМНЫЙ ПАРСЕР (спецсимволы + пустые строки)
        if (strlen(input) == 0) continue;
        char *sp = strchr(input, ' ');
        char *args = "";
        if (sp) { *sp = '\0'; args = sp + 1; }
        char *cmd = input;
        
        char abuf[512]; strncpy(abuf, args, 511); abuf[511]='\0';
        char *sv2; 
        char *a1=strtok_r(abuf," ",&sv2), *a2=strtok_r(NULL," ",&sv2), *a3=strtok_r(NULL," ",&sv2);
        char *arg1=a1, *arg2=a2, *arg3=a3;
        
        if (strcmp(cmd, "help") == 0) print_help();
        else if (strcmp(cmd, "sysinfo") == 0) cmd_sysinfo();
        else if (strcmp(cmd, "whoami") == 0) cmd_whoami();
        else if (strcmp(cmd, "groups") == 0) cmd_groups_list();
        else if (strcmp(cmd, "su") == 0) {
            if (arg1 && strcmp(arg1, "header") == 0) {
                current_user.uid = 0; current_user.is_root = 1; current_user.capabilities = 0xFFFFFFFF;
                strcpy(current_user.username, "root");
                printf(C_BRIGHT_RED "[ROOT] Права получены!\n" C_RESET);
            } else printf(C_BRIGHT_RED "[ERROR] Неверный пароль\n" C_RESET);
        }
        else if (strcmp(cmd, "adduser") == 0) cmd_adduser(arg1);
        else if (strcmp(cmd, "ps") == 0) cmd_ps();
        else if (strcmp(cmd, "service") == 0) cmd_service(arg1, arg2);
        else if (strcmp(cmd, "pkg") == 0) cmd_pkg_real(arg1, arg2);
        else if (strcmp(cmd, "repo") == 0) cmd_repo(arg1, arg2);
        else if (strcmp(cmd, "ifconfig") == 0) cmd_ifconfig();
        else if (strcmp(cmd, "ping") == 0) cmd_ping(arg1);
        else if (strcmp(cmd, "google") == 0 || strcmp(cmd, "g") == 0) {
            if (!arg1) printf(C_BRIGHT_RED "Использование: google <запрос>\n" C_RESET);
            else {
                printf(C_CYAN "[WEB] Поиск: %s...\n" C_RESET, arg1);
                char q[512];
                snprintf(q, sizeof(q), "am start -a android.intent.action.VIEW -d 'https://www.google.com/search?q=%s' > /dev/null 2>&1", arg1);
                system(q);
            }
        }
        else if (strcmp(cmd, "domen") == 0 || strcmp(cmd, "d") == 0) cmd_domen(arg1);
        else if (strcmp(cmd, "bash") == 0 || strcmp(cmd, "sh") == 0) {
            if (strlen(args)==0) printf(C_BRIGHT_RED "Использование: bash <команда>\n" C_RESET);
            else {
                printf(C_GRAY "[BASH] > %s\n" C_RESET, args);
                system(args);
            }
        }
        // Файловые команды
        else if (strcmp(cmd, "ls") == 0) cmd_ls();
        else if (strcmp(cmd, "cat") == 0) cmd_cat(arg1);
        else if (strcmp(cmd, "touch") == 0) cmd_touch(arg1);
        else if (strcmp(cmd, "rm") == 0) cmd_rm(arg1);
        else if (strcmp(cmd, "mv") == 0) cmd_mv(arg1, arg2);
        else if (strcmp(cmd, "cp") == 0) cmd_cp(arg1, arg2);
        else if (strcmp(cmd, "mkdir") == 0) cmd_mkdir(arg1);
        else if (strcmp(cmd, "pwd") == 0) cmd_pwd();
        
        // Системные утилиты
        else if (strcmp(cmd, "uptime") == 0) cmd_uptime_util();
        else if (strcmp(cmd, "which") == 0) cmd_which(arg1);
        else if (strcmp(cmd, "who") == 0) cmd_who();
        else if (strcmp(cmd, "uname") == 0) cmd_uname(arg1);
        
        // FIX И ZEW - Система контроля версий кода
        else if (strcmp(cmd, "fix") == 0) {
            char fc[600];
            snprintf(fc, sizeof(fc), "./fix.sh %s %s %s", arg1 ? arg1 : "", arg2 ? arg2 : "", arg3 ? arg3 : "");
            system(fc);
        }
        else if (strcmp(cmd, "zew") == 0) {
            system("./zew.sh");
        }

        else if (strcmp(cmd, "clear") == 0) { drv_clear_screen(); print_boot_screen(); }
        else if (strcmp(cmd, "date") == 0) { time_t t = time(NULL); printf("%s", ctime(&t)); }
        else if (strcmp(cmd, "version") == 0) printf("%s v%s\n", KERNEL_NAME, KERNEL_VERSION);
        else if (strcmp(cmd, "panic") == 0) { if (check_cap(8)) kernel_panic("Root panic"); }
        // EXIT БЕЗ ПРОВЕРКИ ПРАВ
        else if (strcmp(cmd, "hide") == 0) {
            is_hidden = 1;
            drv_clear_screen(); print_boot_screen(); 
        }
        else if (strcmp(cmd, "show") == 0) {
            is_hidden = 0;
            drv_clear_screen(); print_boot_screen();
        }
        else if (strcmp(cmd, "hide") == 0) { is_hidden = 1; drv_clear_screen(); print_boot_screen(); }
        else if (strcmp(cmd, "show") == 0) { is_hidden = 0; drv_clear_screen(); print_boot_screen(); }
                else if (strcmp(cmd, "settings") == 0 || strcmp(cmd, "set") == 0) {
            // Переход в папку настроек
            mkdir("Settings", 0755); 
            if (chdir("Settings") != 0) {
                printf(C_BRIGHT_RED "[ERROR] Не удалось перейти в Settings\n" C_RESET);
            }
            printf(C_CYAN "[SETTINGS] Переход в папку настроек...\n" C_RESET);
            // Сразу показываем help для настроек
            printf(C_BRIGHT_RED "=== SETTINGS HELP ===\n" C_RESET);
            printf(" eng  - Switch interface to English\n");
            printf(" rus  - Переключить интерфейс на русский\n");
            printf(" back - Вернуться в домашнюю папку\n");
        }
        else if (strcmp(cmd, "eng") == 0 && getcwd(cwd, sizeof(cwd)) && strstr(cwd, "Settings")) {
            lang = "eng";
            printf(C_GREEN "[OK] Interface language switched to English.\n" C_RESET);
            system("termux-input-method show > /dev/null 2>&1 &");
        }
        else if (strcmp(cmd, "rus") == 0 && getcwd(cwd, sizeof(cwd)) && strstr(cwd, "Settings")) {
            lang = "rus";
            printf(C_GREEN "[ОК] Язык интерфейса переключен на русский.\n" C_RESET);
            // Хак через Termux API: пробуем "встряхнуть" ввод
            system("termux-input-method show > /dev/null 2>&1 &");
        }
        else if (strcmp(cmd, "back") == 0 && getcwd(cwd, sizeof(cwd)) && strstr(cwd, "Settings")) {
            const char *home = getenv("HOME");
            if (home) chdir(home);
            printf(C_CYAN "[HOME] Возврат в домашнюю папку.\n" C_RESET);
        }
        else if (strcmp(cmd, "cd") == 0) {
            if (arg1) {
                if (chdir(arg1) != 0) printf(C_BRIGHT_RED "cd: '%s': No such file or directory\n" C_RESET, arg1);
            } else {
                const char *home = getenv("HOME");
                if (home) chdir(home);
            }
        }
        else if (strcmp(cmd, "vim") == 0 || strcmp(cmd, "vi") == 0 || strcmp(cmd, "edit") == 0) {
            // Проверяем, установлен ли Vim
            if (system("test -f $PREFIX/bin/vim || which vim > /dev/null 2>&1") != 0) {
                printf(C_BRIGHT_RED "[ERROR] Vim не установлен!\n" C_RESET);
                printf(C_YELLOW "[HINT] Установите командой: pkg install vim\n" C_RESET);
            } else {
                if (!arg1) {
                    printf(C_BRIGHT_RED "Использование: vim <файл>\n" C_RESET);
                    printf(C_GRAY "Пример: vim main.c\n" C_RESET);
                } else {
                    char vim_cmd[512];
                    // Пытаемся найти vim в PATH или используем полный путь Termux
            char *vim_path = getenv("PREFIX");
            char final_vim[64];
            if (vim_path) snprintf(final_vim, sizeof(final_vim), "%s/bin/vim", vim_path);
            else strcpy(final_vim, "vim"); // Фоллбэк
            
            snprintf(vim_cmd, sizeof(vim_cmd), "%s %s", final_vim, arg1);
                    system(vim_cmd);
                    drv_clear_screen(); 
                    print_boot_screen();
                }
            }
        }
        else if (strcmp(cmd, "exit") == 0) { 
            printf(C_BRIGHT_RED "Завершение сессии...\n" C_RESET);
            kernel_shutdown(); 
            break; 
        }
        // FIX И ZEW
        else if (strcmp(cmd,"fix")==0) {
            char fc[600]; snprintf(fc,sizeof(fc),"./fix.sh %s %s %s", arg1?arg1:"", arg2?arg2:"", arg3?arg3:""); system(fc);
        }
        else if (strcmp(cmd,"zew")==0) system("./zew.sh");
        else if (strlen(cmd)==1 && (cmd[0]=='1'||cmd[0]=='2'||cmd[0]=='3')) {
            if(cmd[0]=='3') { printf(C_BRIGHT_RED "[FIX] Откат...\n"C_RESET); system("./zew.sh"); }
            else if(cmd[0]=='1') printf(C_GREEN "[FIX] Принято.\n"C_RESET);
            else printf(C_YELLOW "[FIX] Пометка сделана.\n"C_RESET);
        }
        else if (strcmp(cmd, "cd") == 0) {
            if (!arg1) {
                const char *home = getenv("HOME");
                if (home) chdir(home);
            } else {
                // Используем силу Termux: переходим через bash и узнаем путь
                char sys_cmd[600];
                snprintf(sys_cmd, sizeof(sys_cmd), "cd %s && pwd", arg1);
                
                FILE *fp = popen(sys_cmd, "r");
                if (fp) {
                    char new_path[512];
                    if (fgets(new_path, sizeof(new_path), fp)) {
                        new_path[strcspn(new_path, "\n")] = 0; 
                        
                        if (chdir(new_path) == 0) {
                            printf(C_GREEN "[CD] Переход в: %s\n" C_RESET, new_path);
                        } else {
                            printf(C_BRIGHT_RED "[ERROR] Нет такой папки: %s\n" C_RESET, arg1);
                        }
                    }
                    pclose(fp);
                }
            }
        }

                else if (strcmp(cmd, "cd") == 0) {
            if (!arg1) { 
                const char *home = getenv("HOME"); 
                if (home) chdir(home); 
            } else {
                char sys_cmd[600];
                snprintf(sys_cmd, sizeof(sys_cmd), "cd %s && pwd", arg1);
                FILE *fp = popen(sys_cmd, "r");
                if (fp) {
                    char new_path[512];
                    if (fgets(new_path, sizeof(new_path), fp)) {
                        new_path[strcspn(new_path, "\n")] = 0;
                        if (chdir(new_path) == 0) 
                            printf(C_GREEN "[CD] OK: %s\n" C_RESET, new_path);
                        else 
                            printf(C_BRIGHT_RED "[ERROR] Нет папки: %s\n" C_RESET, arg1);
                    }
                    pclose(fp);
                }
            }
        }

        else printf(C_BRIGHT_RED "Неизвестная команда: %s\n" C_RESET, cmd);
        
// free(temp_input);
    }
}

}


// main() removed to avoid duplicate symbol
