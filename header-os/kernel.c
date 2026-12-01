#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define KERNEL_VERSION "0.1.0"
#define KERNEL_NAME "header"

typedef struct {
    int running;
    int panic_mode;
    char last_error[256];
} KernelState;

KernelState kernel_state = {0};

void kernel_panic(const char *message) {
    kernel_state.panic_mode = 1;
    kernel_state.running = 0;
    
    printf("\n========================================\n");
    printf("KERNEL PANIC!\n");
    printf("System: %s v%s\n", KERNEL_NAME, KERNEL_VERSION);
    printf("Error: %s\n", message);
    printf("========================================\n\n");
    
    strncpy(kernel_state.last_error, message, sizeof(kernel_state.last_error) - 1);
    exit(1);
}

int kernel_init() {
    printf("[%s] Initializing kernel v%s...\n", KERNEL_NAME, KERNEL_VERSION);
    kernel_state.running = 1;
    kernel_state.panic_mode = 0;
    memset(kernel_state.last_error, 0, sizeof(kernel_state.last_error));
    printf("[%s] Kernel initialized successfully\n", KERNEL_NAME);
    return 0;
}

int kernel_is_running() {
    return kernel_state.running && !kernel_state.panic_mode;
}

void kernel_shutdown() {
    printf("[%s] Shutting down...\n", KERNEL_NAME);
    kernel_state.running = 0;
}
