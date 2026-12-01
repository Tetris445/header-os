#ifndef DRIVERS_H
#define DRIVERS_H
#include <termios.h>
typedef struct { char name[16]; int initialized; void (*init)(void); void (*exit)(void); } Driver;
extern Driver disp_driver;
extern Driver kbd_driver;
void register_driver(Driver *drv);
void init_all_drivers();
void exit_all_drivers();
void drv_clear_screen();
void drv_set_color(const char *code);
void drv_goto(int x, int y);
int drv_read_char();
#endif
