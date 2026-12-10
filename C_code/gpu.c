#define _GNU_SOURCE
#include <strings.h>
#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <limits.h>
#include "sysinfo.h"
#include "collect.h"

static int parse_vendor_line(
    const char *line,
    char *vname,
    size_t vname_size
) {
    if (!line ||
        !vname ||
        vname_size == 0) {
        return 0;
    }

    const char *name = line + 4;

    while (
        *name == ' ' ||
        *name == '\t'
    ) {
        name++;
    }

    snprintf(
        vname,
        vname_size,
        "%.*s",
        (int)(vname_size - 1),
        name
    );

    vname[strcspn(vname, "\n")] = '\0';

    return 1;
}
static int parse_device_line(
    const char *line,
    unsigned device,
    char *dname,
    size_t dname_size
) {
    if (!line ||
        !dname ||
        dname_size == 0) {
        return 0;
    }

    unsigned dv;

    if (
        sscanf(
            line + 1,
            "%4x",
            &dv
        ) != 1 ||
        dv != device
    ) {
        return 0;
    }

    const char *name = line + 5;

    while (
        *name == ' ' ||
        *name == '\t'
    ) {
        name++;
    }

    snprintf(
        dname,
        dname_size,
        "%.*s",
        (int)(dname_size - 1),
        name
    );

    dname[strcspn(dname, "\n")] = '\0';

    return 1;
}
static int pci_ids_lookup(
    const char *path,
    unsigned vendor,
    unsigned device,
    char *vname,
    size_t vname_size,
    char *dname,
    size_t dname_size
) {
    FILE *fp = fopen(path, "r");
    if (!fp) return 0;

    char line[512];

    int in_vendor = 0;
    int found_vendor = 0;
    int found_device = 0;

    while (fgets(line, sizeof(line), fp)) {
        if (
            line[0] == '#' ||
            line[0] == '\n'
        ) {
            continue;
        }

        if (
            line[0] == '\t' &&
            line[1] == '\t'
        ) {
            continue;
        }

        if (line[0] == '\t') {
            if (
                in_vendor &&
                parse_device_line(
                    line,
                    device,
                    dname,
                    dname_size
                )
            ) {
                found_device = 1;
                break;
            }

            continue;
        }

        unsigned v;

        if (
            sscanf(
                line,
                "%4x",
                &v
            ) != 1
        ) {
            continue;
        }

        if (v == vendor) {
            in_vendor = 1;

            found_vendor =
                parse_vendor_line(
                    line,
                    vname,
                    vname_size
                );

        } else if (in_vendor) {
            break;
        }
    }

    fclose(fp);

    return found_vendor &&
           found_device;
}
static void get_gpu_info(
    char *out,
    size_t size
) {
    set_default(out, size);
    if (!out || size == 0) return;

    DIR *d =
        opendir("/sys/bus/pci/devices");

    if (!d) return;

    struct dirent *entry;

    while ((entry = readdir(d)) != NULL) {
        if (entry->d_name[0] == '.') {
            continue;
        }

        char class_path[PATH_MAX];

        snprintf(
            class_path,
            sizeof(class_path),
            "/sys/bus/pci/devices/%s/class",
            entry->d_name
        );

        unsigned class_code = 0;

        FILE *cf = fopen(class_path, "r");
        if (!cf) continue;

        int ok =
            fscanf(
                cf,
                "0x%x",
                &class_code
            ) == 1;

        fclose(cf);

        if (!ok ||
            ((class_code >> 16) & 0xFF) != 0x03) {
            continue;
        }

        char vendor_path[PATH_MAX];
        char device_path[PATH_MAX];

        snprintf(
            vendor_path,
            sizeof(vendor_path),
            "/sys/bus/pci/devices/%s/vendor",
            entry->d_name
        );

        snprintf(
            device_path,
            sizeof(device_path),
            "/sys/bus/pci/devices/%s/device",
            entry->d_name
        );

        unsigned vendor = 0;
        unsigned device = 0;

        FILE *vf = fopen(vendor_path, "r");

        int vendor_ok =
            vf &&
            fscanf(
                vf,
                "0x%x",
                &vendor
            ) == 1;

        if (vf) {
            fclose(vf);
        }

        FILE *df = fopen(device_path, "r");

        int device_ok =
            df &&
            fscanf(
                df,
                "0x%x",
                &device
            ) == 1;

        if (df) {
            fclose(df);
        }

        if (!vendor_ok || !device_ok) {
            continue;
        }

        char vname[128] = "";
        char dname[128] = "";

        int resolved = 0;

        const char *ids_paths[] = {
            "/usr/share/hwdata/pci.ids",
            "/usr/share/misc/pci.ids",
            "/usr/share/pci.ids"
        };

        for (
            size_t i = 0;
            i < sizeof(ids_paths) / sizeof(ids_paths[0]) &&
            !resolved;
            i++
        ) {
            resolved =
                pci_ids_lookup(
                    ids_paths[i],
                    vendor,
                    device,
                    vname,
                    sizeof(vname),
                    dname,
                    sizeof(dname)
                );
        }

        if (resolved) {
            snprintf(
                out,
                size,
                "%s %s",
                vname,
                dname
            );
        } else {
            snprintf(
                out,
                size,
                "PCI %04x:%04x",
                vendor,
                device
            );
        }

        break;
    }

    closedir(d);
}

void sf_collect_gpu_fields(SystemData *data) {
    get_gpu_info(data->gpu_type, sizeof(data->gpu_type));
}
