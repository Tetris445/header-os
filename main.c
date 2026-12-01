#include <stdio.h>

// Объявляем функции, чтобы компилятор их видел
extern int kernel_init();
extern void run_shell();

int main() { 
    kernel_init(); 
    run_shell(); 
    return 0; 
}
