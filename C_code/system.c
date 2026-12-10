#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include "os_detect.h"
#include "sysinfo.h"
#include "collect.h"

static void get_os_name(char *out, size_t size) {
    set_default(out, size);
    if (!out || size == 0) return;
    FILE *fp = fopen("/etc/os-release", "r");
    if (!fp) return;
    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "PRETTY_NAME=", 12) == 0) {
            char *value = line + 12;
            value[strcspn(value, "\n")] = '\0';
            size_t len = strlen(value);
            if (len >= 2 && value[0] == '"' && value[len - 1] == '"') {
                value[len - 1] = '\0';
                value++;
            }
            (void)snprintf(out, size, "%.*s", (int)(size - 1), value);
            break;
        }
    }
    fclose(fp);
}

static void get_kernel(char *out, size_t size) {
    set_default(out, size);
    if (!out || size == 0) return;
    struct utsname info;
    if (uname(&info) == 0) (void)snprintf(out, size, "%s", info.release);
}

static void get_shell_info(char *out, size_t size) {
    set_default(out, size);
    if (!out || size == 0) return;
    const char *shell = getenv("SHELL");
    if (!shell || shell[0] == '\0') return;
    const char *slash = strrchr(shell, '/');
    (void)snprintf(out, size, "%s", slash ? slash + 1 : shell);
}

static void get_os_age(char *out, size_t size) {
    set_default(out, size);
    if (!out || size == 0) return;
    struct statx stx;
    if (statx(AT_FDCWD, "/", 0, STATX_BTIME, &stx) == 0 &&
        (stx.stx_mask & STATX_BTIME)) {
        time_t birth = stx.stx_btime.tv_sec;
        struct tm tm_info;
        if (localtime_r(&birth, &tm_info)) {
            (void)strftime(out, size, "%Y-%m-%d", &tm_info);
        }
    }
}

static void get_os_uptime(char *out, size_t size) {
    set_default(out, size);
    if (!out || size == 0) return;
    FILE *fp = fopen("/proc/uptime", "r");
    if (!fp) return;
    double seconds = 0.0;
    int ok = fscanf(fp, "%lf", &seconds) == 1;
    fclose(fp);
    if (!ok || seconds < 0.0) return;

    long long total_minutes = (long long)(seconds / 60.0);
    long long days = total_minutes / 1440;
    long long hours = (total_minutes / 60) % 24;
    long long minutes = total_minutes % 60;

    if (days > 0) {
        (void)snprintf(out, size, "%lld day%s, %lld hour%s, %lld minute%s",
                       days, days == 1 ? "" : "s",
                       hours, hours == 1 ? "" : "s",
                       minutes, minutes == 1 ? "" : "s");
    } else {
        (void)snprintf(out, size, "%lld hour%s, %lld minute%s",
                       hours, hours == 1 ? "" : "s",
                       minutes, minutes == 1 ? "" : "s");
    }
}

static void read_release_value(const char *key, char *out, size_t size) {
    FILE *fp = fopen("/etc/os-release", "r");
    if (!fp || !out || size == 0) {
        if (fp) fclose(fp);
        return;
    }
    char line[512];
    size_t key_len = strlen(key);
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, key, key_len) == 0 && line[key_len] == '=') {
            char *value = line + key_len + 1;
            value[strcspn(value, "\r\n")] = '\0';
            size_t len = strlen(value);
            if (len >= 2 && value[0] == '"' && value[len - 1] == '"') {
                value[len - 1] = '\0';
                value++;
            }
            (void)snprintf(out, size, "%s", value);
            break;
        }
    }
    fclose(fp);
}

static void read_dmi_value(const char *name, char *out, size_t size) {
    char path[256];
    int n = snprintf(path, sizeof(path), "/sys/devices/virtual/dmi/id/%s", name);
    if (n < 0 || (size_t)n >= sizeof(path)) return;
    FILE *fp = fopen(path, "r");
    if (!fp) return;
    if (fgets(out, (int)size, fp)) out[strcspn(out, "\r\n")] = '\0';
    fclose(fp);
}

void sf_collect_system_fields(SystemData *data) {
    get_os_name(data->os_name, sizeof(data->os_name));
    get_kernel(data->kernel, sizeof(data->kernel));
    get_shell_info(data->shell_info, sizeof(data->shell_info));
    get_os_age(data->os_age, sizeof(data->os_age));
    get_os_uptime(data->os_uptime, sizeof(data->os_uptime));
    read_release_value("ID", data->os_id, sizeof(data->os_id));
    read_release_value("ID_LIKE", data->os_like, sizeof(data->os_like));

    read_dmi_value("product_name", data->host, sizeof(data->host));
    char vendor[80] = "";
    read_dmi_value("sys_vendor", vendor, sizeof(vendor));
    if (vendor[0] && strcmp(data->host, "N/A") != 0) {
        (void)snprintf(data->model, sizeof(data->model), "%.70s %.85s",
                       vendor, data->host);
    } else if (vendor[0]) {
        (void)snprintf(data->model, sizeof(data->model), "%s", vendor);
    } else if (strcmp(data->host, "N/A") != 0) {
        (void)snprintf(data->model, sizeof(data->model), "%s", data->host);
    }
}
