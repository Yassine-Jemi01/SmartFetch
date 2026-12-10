#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <dirent.h>
#include <time.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/utsname.h>
#include <sys/time.h>
#include <sys/sysctl.h>
#include "os_detect.h"
#include "sysinfo.h"
#include "collect.h"

#if defined(CTL_HW) && defined(HW_MODEL) && !defined(__APPLE__)
static int read_hw_model(char *out, size_t size) {
    int mib[2] = { CTL_HW, HW_MODEL };
    size_t length = size;
    if (!out || size == 0 ||
        sysctl(mib, 2, out, &length, NULL, 0) != 0) return 0;
    out[size - 1] = '\0';
    return out[0] != '\0';
}
#endif

static int count_entries(const char *path) {
    DIR *dir = opendir(path);
    if (!dir) return -1;
    int count = 0;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_name[0] != '.') count++;
    }
    closedir(dir);
    return count;
}

#if defined(__FreeBSD__) || defined(__OpenBSD__)
static int count_command_lines(const char *command) {
    FILE *fp = popen(command, "r");
    if (!fp) return -1;
    int count = 0;
    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        if (line[0] != '\0' && line[0] != '\n') count++;
    }
    int status = pclose(fp);
    return status == 0 ? count : -1;
}
#endif

static void collect_uptime(SystemData *data) {
    struct timeval boot_time;
    size_t length = sizeof(boot_time);
    int ok = 0;
#if defined(__APPLE__)
    ok = sysctlbyname("kern.boottime", &boot_time, &length, NULL, 0) == 0;
#elif defined(CTL_KERN) && defined(KERN_BOOTTIME)
    int mib[2] = { CTL_KERN, KERN_BOOTTIME };
    ok = sysctl(mib, 2, &boot_time, &length, NULL, 0) == 0;
#endif
    if (!ok) return;

    struct timeval now;
    if (gettimeofday(&now, NULL) != 0) return;
    double seconds = difftime(now.tv_sec, boot_time.tv_sec);
    if (seconds < 0.0) return;
    long long total_minutes = (long long)(seconds / 60.0);
    long long days = total_minutes / 1440;
    long long hours = (total_minutes / 60) % 24;
    long long minutes = total_minutes % 60;
    if (days > 0) {
        (void)snprintf(data->os_uptime, sizeof(data->os_uptime),
            "%lld day%s, %lld hour%s, %lld minute%s",
            days, days == 1 ? "" : "s", hours, hours == 1 ? "" : "s",
            minutes, minutes == 1 ? "" : "s");
    } else {
        (void)snprintf(data->os_uptime, sizeof(data->os_uptime),
            "%lld hour%s, %lld minute%s",
            hours, hours == 1 ? "" : "s", minutes, minutes == 1 ? "" : "s");
    }
}

void sf_collect_bsd_fields(SystemData *data) {
    struct utsname info;
    if (uname(&info) == 0) {
#if defined(SF_OS_MACOS)
        (void)snprintf(data->os_name, sizeof(data->os_name), "macOS");
        (void)snprintf(data->os_id, sizeof(data->os_id), "macos");
#elif defined(__FreeBSD__)
        (void)snprintf(data->os_name, sizeof(data->os_name), "FreeBSD");
        (void)snprintf(data->os_id, sizeof(data->os_id), "freebsd");
#elif defined(__OpenBSD__)
        (void)snprintf(data->os_name, sizeof(data->os_name), "OpenBSD");
        (void)snprintf(data->os_id, sizeof(data->os_id), "openbsd");
#else
        (void)snprintf(data->os_name, sizeof(data->os_name), "%s", info.sysname);
#endif
        (void)snprintf(data->kernel, sizeof(data->kernel), "%s", info.release);
    }

    if (gethostname(data->host, sizeof(data->host)) != 0)
        (void)snprintf(data->host, sizeof(data->host), "N/A");
    data->host[sizeof(data->host) - 1] = '\0';

    const char *shell = getenv("SHELL");
    if (shell && shell[0] != '\0') {
        const char *base = strrchr(shell, '/');
        (void)snprintf(data->shell_info, sizeof(data->shell_info), "%s",
                       base ? base + 1 : shell);
    }

#if defined(__APPLE__)
    size_t model_len = sizeof(data->model);
    if (sysctlbyname("hw.model", data->model, &model_len, NULL, 0) != 0)
        (void)snprintf(data->model, sizeof(data->model), "N/A");
    size_t cpu_len = sizeof(data->cpu_name);
    if (sysctlbyname("machdep.cpu.brand_string", data->cpu_name,
                     &cpu_len, NULL, 0) != 0) {
        (void)snprintf(data->cpu_name, sizeof(data->cpu_name), "%s", data->model);
    }
    uint64_t memory = 0;
    size_t memory_len = sizeof(memory);
    if (sysctlbyname("hw.memsize", &memory, &memory_len, NULL, 0) == 0 && memory > 0) {
        (void)snprintf(data->ram_total, sizeof(data->ram_total), "%.1fGi total",
                       (double)memory / (1024.0 * 1024.0 * 1024.0));
    }
#elif defined(CTL_HW) && defined(HW_MODEL)
    if (read_hw_model(data->cpu_name, sizeof(data->cpu_name))) {
        (void)snprintf(data->model, sizeof(data->model), "%s", data->cpu_name);
    }
#endif

#if !defined(__APPLE__) && defined(CTL_HW) && defined(HW_PHYSMEM64)
    int memory_mib[2] = { CTL_HW, HW_PHYSMEM64 };
    uint64_t memory = 0;
    size_t memory_len = sizeof(memory);
    if (sysctl(memory_mib, 2, &memory, &memory_len, NULL, 0) == 0 && memory > 0) {
        (void)snprintf(data->ram_total, sizeof(data->ram_total), "%.1fGi total",
                       (double)memory / (1024.0 * 1024.0 * 1024.0));
    }
#elif !defined(__APPLE__) && defined(CTL_HW) && defined(HW_PHYSMEM)
    int memory_mib[2] = { CTL_HW, HW_PHYSMEM };
    unsigned long memory = 0;
    size_t memory_len = sizeof(memory);
    if (sysctl(memory_mib, 2, &memory, &memory_len, NULL, 0) == 0 && memory > 0) {
        (void)snprintf(data->ram_total, sizeof(data->ram_total), "%.1fGi total",
                       (double)memory / (1024.0 * 1024.0 * 1024.0));
    }
#endif

    collect_uptime(data);

    int packages = -1;
#if defined(__FreeBSD__)
    packages = count_command_lines("pkg info 2>/dev/null");
#elif defined(__OpenBSD__)
    packages = count_command_lines("pkg_info 2>/dev/null");
#endif
    if (packages < 0) packages = count_entries("/var/db/pkg");
    if (packages >= 0) {
        (void)snprintf(data->pkg_manager, sizeof(data->pkg_manager), "pkg");
        (void)snprintf(data->pkgs_total, sizeof(data->pkgs_total), "%d", packages);
    }

    const char *brew_paths[] = {
        "/opt/homebrew/Cellar", "/usr/local/Cellar",
        "/home/linuxbrew/.linuxbrew/Cellar"
    };
    for (size_t i = 0; i < sizeof(brew_paths) / sizeof(brew_paths[0]); i++) {
        int count = count_entries(brew_paths[i]);
        if (count >= 0) {
            (void)snprintf(data->brew_count, sizeof(data->brew_count), "%d", count);
            if (strcmp(data->pkg_manager, "N/A") == 0) {
                (void)snprintf(data->pkg_manager, sizeof(data->pkg_manager), "brew");
                (void)snprintf(data->pkgs_total, sizeof(data->pkgs_total), "%d", count);
            }
            break;
        }
    }
}
