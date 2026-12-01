#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "kernel.h"
#include "drivers.h"

KernelState kernel_state = {0};
User current_user = {"guest", 1000, 1000, 0, 0};
Group groups[MAX_GROUPS];
int group_count = 0;
Process processes[MAX_PROCS];
int proc_count = 0;
Service services[MAX_SERVICES];
int service_count = 0;
NetworkInterface net_ifaces[2];

void kernel_panic(const char *message) {
    kernel_state.panic_mode = 1;
    kernel_state.running = 0;
    printf("\n\033[1;31m========================================\n");
    printf("          KERNEL PANIC!\n");
    printf("System: %s v%s\n", KERNEL_NAME, KERNEL_VERSION);
    printf("Error: %s\n", message);
    printf("========================================\033[0m\n\n");
    strncpy(kernel_state.last_error, message, sizeof(kernel_state.last_error) - 1);
    exit(1);
}

int kernel_init() {
    printf("[%s] Initializing kernel v%s...\n", KERNEL_NAME, KERNEL_VERSION);
    kernel_state.running = 1;
    kernel_state.panic_mode = 0;
    kernel_state.boot_time = time(NULL);
    memset(kernel_state.last_error, 0, sizeof(kernel_state.last_error));

    strcpy(groups[0].name, "root"); groups[0].gid = 0;
    strcpy(groups[1].name, "users"); groups[1].gid = 1000;
    strcpy(groups[2].name, "wheel"); groups[2].gid = 10;
    group_count = 3;

    processes[0].pid = 1; strcpy(processes[0].name, "init"); strcpy(processes[0].status, "RUNNING"); processes[0].start_time = kernel_state.boot_time;
    processes[1].pid = 2; strcpy(processes[1].name, "kthreadd"); strcpy(processes[1].status, "RUNNING"); processes[1].start_time = kernel_state.boot_time;
    processes[2].pid = 3; strcpy(processes[2].name, "header-shell"); strcpy(processes[2].status, "RUNNING"); processes[2].start_time = kernel_state.boot_time;
    proc_count = 3;

    strcpy(services[0].name, "syslog"); services[0].running = 1; services[0].pid = 101;
    strcpy(services[1].name, "cron"); services[1].running = 0; services[1].pid = 0;
    service_count = 2;

    strcpy(net_ifaces[0].iface, "lo"); strcpy(net_ifaces[0].ip, "127.0.0.1"); strcpy(net_ifaces[0].mac, "00:00:00:00:00:00"); net_ifaces[0].up = 1;
    strcpy(net_ifaces[1].iface, "eth0"); strcpy(net_ifaces[1].ip, "192.168.1.445"); strcpy(net_ifaces[1].mac, "AA:BB:CC:DD:EE:FF"); net_ifaces[1].up = 1;

    register_driver(&disp_driver);
    register_driver(&kbd_driver);
    init_all_drivers();

    printf("[%s] Kernel initialized successfully\n", KERNEL_NAME);
    return 0;
}

int kernel_is_running() { return kernel_state.running && !kernel_state.panic_mode; }

void kernel_shutdown() {
    printf("[%s] Shutting down...\n", KERNEL_NAME);
    exit_all_drivers();
    kernel_state.running = 0;
}
