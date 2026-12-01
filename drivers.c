#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include "drivers.h"

static void disp_init() { printf("\033[?25l"); printf(" [disp0] Display driver loaded\n"); }
static void disp_exit() { printf("\033[?25h"); printf("\033[0m"); printf(" [disp0] Display driver unloaded\n"); }
Driver disp_driver = { .name = "disp0", .initialized = 0, .init = disp_init, .exit = disp_exit };

void drv_clear_screen() { printf("\033[2J\033[3J\033[H"); }
void drv_set_color(const char *code) { printf("%s", code); }
void drv_goto(int x, int y) { printf("\033[%d;%dH", y, x); }

static struct termios orig_termios;
static void kbd_init() { printf(" [kbd0] Keyboard driver loaded (cooked mode)\n"); }
static void kbd_exit() { printf(" [kbd0] Keyboard driver unloaded\n"); }
Driver kbd_driver = { .name = "kbd0", .initialized = 0, .init = kbd_init, .exit = kbd_exit };
int drv_read_char() { return getchar(); }

#define MAX_DRIVERS 10
static Driver *drivers[MAX_DRIVERS];
static int driver_count = 0;

void register_driver(Driver *drv) {
    if (driver_count < MAX_DRIVERS) {
        drivers[driver_count++] = drv;
        printf("Registered driver: %s\n", drv->name);
    }
}
void init_all_drivers() {
    printf("\n--- Initializing Drivers ---\n");
    for(int i=0; i<driver_count; i++) { if(!drivers[i]->initialized) { drivers[i]->init(); drivers[i]->initialized=1; } }
    printf("--- Drivers Ready ---\n\n");
}
void exit_all_drivers() {
    printf("\n--- Unloading Drivers ---\n");
    for(int i=driver_count-1; i>=0; i--) { if(drivers[i]->initialized) { drivers[i]->exit(); drivers[i]->initialized=0; } }
}
