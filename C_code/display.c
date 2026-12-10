#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <limits.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif
#include "sysinfo.h"
#include "collect.h"

static void get_screen_info(
    char *out,
    size_t size
) {
    set_default(out, size);
    if (!out || size == 0) return;

    DIR *d = opendir("/sys/class/drm");
    if (!d) return;

    long best_area = 0;
    char best_mode[64] = "";

    struct dirent *entry;

    while ((entry = readdir(d)) != NULL) {
        if (entry->d_name[0] == '.') {
            continue;
        }

        if (
            strstr(entry->d_name, "Writeback") ||
            strstr(entry->d_name, "Virtual")
        ) {
            continue;
        }

        char status_path[PATH_MAX];

        snprintf(
            status_path,
            sizeof(status_path),
            "/sys/class/drm/%s/status",
            entry->d_name
        );

        char status[32] = "";

        FILE *sf = fopen(status_path, "r");
        if (!sf) continue;

        if (fgets(status, sizeof(status), sf)) {
            status[strcspn(status, "\n")] = '\0';
        }

        fclose(sf);

        if (strcmp(status, "connected") != 0) {
            continue;
        }

        char modes_path[PATH_MAX];

        snprintf(
            modes_path,
            sizeof(modes_path),
            "/sys/class/drm/%s/modes",
            entry->d_name
        );

        FILE *mf = fopen(modes_path, "r");
        if (!mf) continue;

        char mode[64];

        /*
         * Check all available modes instead of
         * stopping after the first one.
         */
        while (fgets(mode, sizeof(mode), mf)) {
            mode[strcspn(mode, "\n")] = '\0';

            int w = 0;
            int h = 0;

            if (
                sscanf(
                    mode,
                    "%dx%d",
                    &w,
                    &h
                ) == 2 &&
                w > 0 &&
                h > 0
            ) {
                long area =
                    (long)w * (long)h;

                if (area > best_area) {
                    best_area = area;

                    snprintf(
                        best_mode,
                        sizeof(best_mode),
                        "%s",
                        mode
                    );
                }
            }
        }

        fclose(mf);
    }

    closedir(d);

    if (best_area > 0) {
        snprintf(
            out,
            size,
            "%s",
            best_mode
        );
    }
}

void sf_collect_display_fields(SystemData *data) {
    get_screen_info(data->screen_info, sizeof(data->screen_info));
}
