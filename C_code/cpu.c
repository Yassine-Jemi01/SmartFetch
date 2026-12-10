#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <dirent.h>
#include <limits.h>
#include "sysinfo.h"
#include "collect.h"

static void get_cpu_name(char *out, size_t size) {
    set_default(out, size);
    if (!out || size == 0) return;

    FILE *fp = fopen("/proc/cpuinfo", "r");
    if (!fp) return;

    char line[256];

    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "model name", 10) == 0) {
            char *colon = strchr(line, ':');

            if (colon) {
                colon++;

                while (*colon == ' ' || *colon == '\t') {
                    colon++;
                }

                colon[strcspn(colon, "\n")] = '\0';

                snprintf(out, size, "%s", colon);
            }

            break;
        }
    }

    fclose(fp);
}
static void get_cpu_temp(char *out, size_t size) {
    set_default(out, size);
    if (!out || size == 0) return;

    DIR *d = opendir("/sys/class/thermal");
    if (!d) return;

    char best_path[PATH_MAX] = "";
    struct dirent *entry;

    while ((entry = readdir(d)) != NULL) {
        if (strncmp(entry->d_name, "thermal_zone", 12) != 0) {
            continue;
        }

        char type_path[PATH_MAX];

        snprintf(
            type_path,
            sizeof(type_path),
            "/sys/class/thermal/%s/type",
            entry->d_name
        );

        char type[64] = "";

        FILE *tf = fopen(type_path, "r");

        if (tf) {
            if (fgets(type, sizeof(type), tf)) {
                type[strcspn(type, "\n")] = '\0';
            }

            fclose(tf);
        }

        if (strcasestr(type, "x86_pkg_temp") ||
            strcasestr(type, "cpu")) {

            snprintf(
                best_path,
                sizeof(best_path),
                "/sys/class/thermal/%s/temp",
                entry->d_name
            );

            break;
        }
    }

    closedir(d);

    if (best_path[0] == '\0') {
        return;
    }

    FILE *tf = fopen(best_path, "r");
    if (!tf) return;

    long milli = 0;

    if (fscanf(tf, "%ld", &milli) == 1) {
        snprintf(
            out,
            size,
            "%.1f°C",
            (double)milli / 1000.0
        );
    }

    fclose(tf);
}

void sf_collect_cpu_fields(SystemData *data) {
    get_cpu_name(data->cpu_name, sizeof(data->cpu_name));
    get_cpu_temp(data->cpu_temp, sizeof(data->cpu_temp));
}
