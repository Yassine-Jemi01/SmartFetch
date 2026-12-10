#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <limits.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif
#include "sysinfo.h"
#include "collect.h"

static int read_integer(const char *path, int *value) {
    FILE *fp = fopen(path, "r");
    if (!fp) return 0;
    int ok = fscanf(fp, "%d", value) == 1;
    fclose(fp);
    return ok;
}

void sf_collect_battery_fields(SystemData *data) {
    DIR *dir = opendir("/sys/class/power_supply");
    if (!dir) return;

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_name[0] == '.') continue;

        char path[PATH_MAX];
        int n = snprintf(path, sizeof(path),
                         "/sys/class/power_supply/%s/type", entry->d_name);
        if (n < 0 || (size_t)n >= sizeof(path)) continue;

        char type[32] = "";
        FILE *fp = fopen(path, "r");
        if (!fp) continue;
        if (fgets(type, sizeof(type), fp)) type[strcspn(type, "\r\n")] = '\0';
        fclose(fp);
        if (strcmp(type, "Battery") != 0) continue;

        int capacity = -1;
        n = snprintf(path, sizeof(path),
                     "/sys/class/power_supply/%s/capacity", entry->d_name);
        if (n >= 0 && (size_t)n < sizeof(path)) (void)read_integer(path, &capacity);

        char status[32] = "Unknown";
        n = snprintf(path, sizeof(path),
                     "/sys/class/power_supply/%s/status", entry->d_name);
        if (n >= 0 && (size_t)n < sizeof(path)) {
            fp = fopen(path, "r");
            if (fp) {
                if (fgets(status, sizeof(status), fp)) {
                    status[strcspn(status, "\r\n")] = '\0';
                }
                fclose(fp);
            }
        }

        data->battery_present = 1;
        if (capacity >= 0 && capacity <= 100) {
            snprintf(data->battery, sizeof(data->battery), "%d%% (%s)",
                     capacity, status);
        } else {
            snprintf(data->battery, sizeof(data->battery), "%s", status);
        }
        break;
    }
    closedir(dir);
}
