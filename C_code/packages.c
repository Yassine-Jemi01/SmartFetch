#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <limits.h>
#include <sys/stat.h>
#include "sysinfo.h"
#include "collect.h"

static int count_dir_entries(
    const char *path
) {
    DIR *d = opendir(path);
    if (!d) return -1;

    int count = 0;
    struct dirent *entry;

    while ((entry = readdir(d)) != NULL) {
        if (entry->d_name[0] == '.') {
            continue;
        }

        count++;
    }

    closedir(d);

    return count;
}
static int flatpak_count_via_cli(void) {
    FILE *fp = popen(
        "flatpak list --app --columns=application 2>/dev/null",
        "r"
    );

    if (!fp) return -1;

    int count = 0;
    char line[256];

    while (fgets(line, sizeof(line), fp)) {
        if (
            line[
                strspn(
                    line,
                    " \t\r\n"
                )
            ] != '\0'
        ) {
            count++;
        }
    }

    int status = pclose(fp);

    return status == 0
        ? count
        : -1;
}
static void get_flatpak_count(
    char *out,
    size_t size
) {
    set_default(out, size);
    if (!out || size == 0) return;

    int cli_count =
        flatpak_count_via_cli();

    if (cli_count >= 0) {
        snprintf(
            out,
            size,
            "%d",
            cli_count
        );

        return;
    }

    int total = 0;
    int checked_any = 0;

    int sys_count =
        count_dir_entries(
            "/var/lib/flatpak/app"
        );

    if (sys_count >= 0) {
        total += sys_count;
        checked_any = 1;
    }

    const char *home =
        getenv("HOME");

    if (home) {
        char user_path[PATH_MAX];

        snprintf(
            user_path,
            sizeof(user_path),
            "%s/.local/share/flatpak/app",
            home
        );

        int user_count =
            count_dir_entries(user_path);

        if (user_count >= 0) {
            total += user_count;
            checked_any = 1;
        }
    }

    if (checked_any) {
        snprintf(
            out,
            size,
            "%d",
            total
        );
    }
}

static void optional_count(char *out, size_t size, const char *path) {
    int count = count_dir_entries(path);
    if (count >= 0) snprintf(out, size, "%d", count);
}

void sf_collect_package_fields(SystemData *data) {
    get_flatpak_count(data->flatpak_count, sizeof(data->flatpak_count));

    optional_count(data->nix_count, sizeof(data->nix_count), "/nix/var/nix/profiles");
    optional_count(data->snap_count, sizeof(data->snap_count), "/var/lib/snapd/snaps");

    const char *brew_paths[] = {
        getenv("HOMEBREW_PREFIX"),
        "/home/linuxbrew/.linuxbrew/Cellar",
        "/opt/homebrew/Cellar",
        "/usr/local/Cellar"
    };
    for (size_t i = 0; i < sizeof(brew_paths) / sizeof(brew_paths[0]); i++) {
        if (!brew_paths[i] || brew_paths[i][0] == '\0') continue;
        char path[PATH_MAX];
        int n = snprintf(path, sizeof(path), "%s%sCellar", brew_paths[i],
                         (strstr(brew_paths[i], "Cellar") != NULL) ? "" : "/");
        if (n >= 0 && (size_t)n < sizeof(path) &&
            count_dir_entries(path) >= 0) {
            optional_count(data->brew_count, sizeof(data->brew_count), path);
            break;
        }
    }

    const char *cargo_home = getenv("CARGO_HOME");
    const char *home = getenv("HOME");
    char cargo_path[PATH_MAX];
    int n;
    if (cargo_home && cargo_home[0] != '\0') {
        n = snprintf(cargo_path, sizeof(cargo_path), "%s/bin", cargo_home);
    } else if (home && home[0] != '\0') {
        n = snprintf(cargo_path, sizeof(cargo_path), "%s/.cargo/bin", home);
    } else {
        n = -1;
    }
    if (n >= 0 && (size_t)n < sizeof(cargo_path)) {
        optional_count(data->cargo_count, sizeof(data->cargo_count), cargo_path);
    }
}
