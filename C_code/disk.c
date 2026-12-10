#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <mntent.h>
#include <sys/statvfs.h>
#include "sysinfo.h"
#include "collect.h"

static void get_storage_info(
    char *out,
    size_t size
) {
    set_default(out, size);
    if (!out || size == 0) return;

    FILE *mtab =
        setmntent("/proc/mounts", "r");

    if (!mtab) return;

    struct mntent entry;
    char strings_buf[4096];
    struct mntent *m;

    char device[256] = "";
    char fstype[64] = "";

    int found = 0;

    while (
        (m = getmntent_r(
            mtab,
            &entry,
            strings_buf,
            sizeof(strings_buf)
        )) != NULL
    ) {
        if (strcmp(m->mnt_dir, "/") == 0) {
            snprintf(
                device,
                sizeof(device),
                "%s",
                m->mnt_fsname
            );

            snprintf(
                fstype,
                sizeof(fstype),
                "%s",
                m->mnt_type
            );

            found = 1;
            break;
        }
    }

    endmntent(mtab);

    if (!found) return;

    struct statvfs vfs;

    if (statvfs("/", &vfs) != 0) {
        snprintf(
            out,
            size,
            "%s (%s)",
            device,
            fstype
        );

        return;
    }

    double total_gb =
        (double)vfs.f_blocks *
        (double)vfs.f_frsize /
        (1024.0 * 1024.0 * 1024.0);

    /*
     * f_bavail is the amount of free space available
     * to an unprivileged user.
     */
    double available_gb =
        (double)vfs.f_bavail *
        (double)vfs.f_frsize /
        (1024.0 * 1024.0 * 1024.0);

    double used_gb =
        total_gb - available_gb;

    if (used_gb < 0.0) {
        used_gb = 0.0;
    }

    snprintf(
        out,
        size,
        "%s (%s) %.1fG/%.1fG",
        device,
        fstype,
        used_gb,
        total_gb
    );
}

void sf_collect_disk_fields(SystemData *data) {
    get_storage_info(data->storage_info, sizeof(data->storage_info));
}
