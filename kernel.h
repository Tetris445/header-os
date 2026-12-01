#ifndef KERNEL_H
#define KERNEL_H
#include <time.h>
#define KERNEL_VERSION "0.1.4"
#define KERNEL_NAME "header"
#define MAX_USERS 10
#define MAX_GROUPS 5
#define MAX_PROCS 20
#define MAX_SERVICES 10
typedef struct { char name[32]; int gid; } Group;
typedef struct { char username[32]; int uid; int gid; int is_root; unsigned long capabilities; } User;
extern User current_user;
extern Group groups[MAX_GROUPS]; extern int group_count;
typedef struct { int pid; char name[32]; char status[16]; time_t start_time; } Process;
typedef struct { char name[32]; int running; int pid; } Service;
extern Process processes[MAX_PROCS]; extern int proc_count;
extern Service services[MAX_SERVICES]; extern int service_count;
typedef struct { char iface[8]; char ip[16]; char mac[18]; int up; } NetworkInterface;
extern NetworkInterface net_ifaces[2];
typedef struct { int running; int panic_mode; char last_error[256]; time_t boot_time; } KernelState;
extern KernelState kernel_state;
void kernel_panic(const char *message);
int kernel_init();
int kernel_is_running();
void kernel_shutdown();
#endif
