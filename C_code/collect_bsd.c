#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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

static int read_sysctl_string(int *mib, unsigned int mib_len,
                              char *out, size_t size) {
    size_t needed = size;
    if (!out || size == 0 ||
        sysctl(mib, mib_len, out, &needed, NULL, 0) != 0) {
        return 0;
    }
    out[size - 1] = '\0';
    return out[0] != '\0';
}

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

static void set_uptime(SystemData *data) {
#if defined(CTL_KERN) && defined(KERN_BOOTTIME)
    int mib[2] = { CTL_KERN, KERN_BOOTTIME };
    struct timeval boot_time;
    size_t length = sizeof(boot_time);
    if (sysctl(mib, 2, &boot_time, &length, NULL, 0) == 0) {
        struct timeval now;
        if (gettimeofday(&now, NULL) == 0) {
            double seconds = difftime(now.tv_sec, boot_time.tv_sec);
            if (seconds >= 0.0) {
                long long minutes = (long long)(seconds / 60.0);
                long long days = minutes / 1440;
                long long hours = (minutes / 60) % 24;
                long long mins = minutes % 60;
                if (days > 0) {
                    snprintf(data->os_uptime, sizeof(data->os_uptime),
                             "%lld day%s, %lld hour%s, %lld minute%s",
                             days, days == 1 ? "" : "s",
                             hours, hours == 1 ? "" : "s",
                             mins, mins == 1 ? "" : "s");
                } else {
                    snprintf(data->os_uptime, sizeof(data->os_uptime),
                             "%lld hour%s, %lld minute%s",
                             hours, hours == 1 ? "" : "s",
                             mins, mins == 1 ? "" : "s");
                }
            }
        }
    }
#else
    (void)data;
#endif
}

void sf_collect_bsd_fields(SystemData *data) {
    struct utsname info;
    if (uname(&info) == 0) {
#if defined(SF_OS_MACOS)
        snprintf(data->os_name, sizeof(data->os_name), "macOS");
        snprintf(data->os_id, sizeof(data->os_id), "macos");
#elif defined(__FreeBSD__)
        snprintf(data->os_name, sizeof(data->os_name), "FreeBSD");
        snprintf(data->os_id, sizeof(data->os_id), "freebsd");
#elif defined(__OpenBSD__)
        snprintf(data->os_name, sizeof(data->os_name), "OpenBSD");
        snprintf(data->os_id, sizeof(data->os_id), "openbsd");
#else
        snprintf(data->os_name, sizeof(data->os_name), "%s", info.sysname);
#endif
        snprintf(data->kernel, sizeof(data->kernel), "%s", info.release);
    }

    (void)gethostname(data->host, sizeof(data->host));
    data->host[sizeof(data->host) - 1] = '\0';

    const char *shell = getenv("SHELL");
    if (shell && shell[0] != '\0') {
        const char *base = strrchr(shell, '/');
        snprintf(data->shell_info, sizeof(data->shell_info), "%s",
                 base ? base + 1 : shell);
    }

#if defined(CTL_HW) && defined(HW_MODEL)
    int model_mib[2] = { CTL_HW, HW_MODEL };
    (void)read_sysctl_string(model_mib, 2, data->cpu_name,
                             sizeof(data->cpu_name));
    snprintf(data->model, sizeof(data->model), "%s", data->cpu_name);
#endif

#if defined(CTL_HW) && defined(HW_PHYSMEM64)
    int memory_mib[2] = { CTL_HW, HW_PHYSMEM64 };
    unsigned long long memory = 0;
    size_t memory_len = sizeof(memory);
    if (sysctl(memory_mib, 2, &memory, &memory_len, NULL, 0) == 0 && memory > 0) {
        snprintf(data->ram_total, sizeof(data->ram_total), "%.1fGi total",
                 (double)memory / (1024.0 * 1024.0 * 1024.0));
    }
#elif defined(CTL_HW) && defined(HW_PHYSMEM)
    int memory_mib[2] = { CTL_HW, HW_PHYSMEM };
    unsigned long memory = 0;
    size_t memory_len = sizeof(memory);
    if (sysctl(memory_mib, 2, &memory, &memory_len, NULL, 0) == 0 && memory > 0) {
        snprintf(data->ram_total, sizeof(data->ram_total), "%.1fGi total",
                 (double)memory / (1024.0 * 1024.0 * 1024.0));
    }
#endif

    set_uptime(data);

    int packages = count_entries("/var/db/pkg");
    if (packages >= 0) {
        snprintf(data->pkg_manager, sizeof(data->pkg_manager), "pkg");
        snprintf(data->pkgs_total, sizeof(data->pkgs_total), "%d", packages);
    }

    const char *brew_paths[] = {
        "/opt/homebrew/Cellar", "/usr/local/Cellar",
        "/home/linuxbrew/.linuxbrew/Cellar"
    };
    for (size_t i = 0; i < sizeof(brew_paths) / sizeof(brew_paths[0]); i++) {
        int count = count_entries(brew_paths[i]);
        if (count >= 0) {
            snprintf(data->brew_count, sizeof(data->brew_count), "%d", count);
            if (strcmp(data->pkg_manager, "N/A") == 0) {
                snprintf(data->pkg_manager, sizeof(data->pkg_manager), "brew");
                snprintf(data->pkgs_total, sizeof(data->pkgs_total), "%d", count);
            }
            break;
        }
    }
}
