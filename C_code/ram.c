#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "sysinfo.h"
#include "collect.h"

static double kb_to_gib(long long kb) {
    return (double)kb / (1024.0 * 1024.0);
}
static const char *usage_color(double percent) {
    if (percent < 50.0) {
        return "\033[1;32m";
    }

    if (percent < 80.0) {
        return "\033[1;33m";
    }

    return "\033[1;31m";
}
static void get_ram_info(char *out, size_t size) {
    set_default(out, size);
    if (!out || size == 0) return;

    FILE *fp = fopen("/proc/meminfo", "r");
    if (!fp) return;

    long long mem_total = -1;
    long long mem_available = -1;

    char line[256];

    while (fgets(line, sizeof(line), fp)) {
        if (mem_total < 0 &&
            strncmp(line, "MemTotal:", 9) == 0) {

            sscanf(line + 9, "%lld", &mem_total);

        } else if (
            mem_available < 0 &&
            strncmp(line, "MemAvailable:", 13) == 0
        ) {
            sscanf(
                line + 13,
                "%lld",
                &mem_available
            );
        }

        if (mem_total >= 0 &&
            mem_available >= 0) {
            break;
        }
    }

    fclose(fp);

    if (mem_total <= 0) {
        return;
    }

    if (mem_available >= 0 &&
        mem_available <= mem_total) {

        long long used_kb =
            mem_total - mem_available;

        double percent =
            (double)used_kb /
            (double)mem_total *
            100.0;

        snprintf(
            out,
            size,
            "%.1fGi / %.1fGi (%s%.0f%%\033[0m)",
            kb_to_gib(used_kb),
            kb_to_gib(mem_total),
            usage_color(percent),
            percent
        );

    } else {
        snprintf(
            out,
            size,
            "%.1fGi total",
            kb_to_gib(mem_total)
        );
    }
}
static const char *mem_type_name(uint8_t t) {
    static const char *low_types[] = {
        NULL,
        "Other",
        "Unknown",
        "DRAM",
        "EDRAM",
        "VRAM",
        "SRAM",
        "RAM",
        "ROM",
        "FLASH",
        "EEPROM",
        "FEPROM",
        "EPROM",
        "CDRAM",
        "3DRAM",
        "SDRAM",
        "SGRAM",
        "RDRAM",
        "DDR",
        "DDR2",
        "DDR2 FB-DIMM"
    };

    static const struct {
        uint8_t code;
        const char *name;
    } high_types[] = {
        {0x18, "DDR3"},
        {0x19, "FBD2"},
        {0x1A, "DDR4"},
        {0x1B, "LPDDR"},
        {0x1C, "LPDDR2"},
        {0x1D, "LPDDR3"},
        {0x1E, "LPDDR4"},
        {0x20, "HBM"},
        {0x21, "HBM2"},
        {0x22, "DDR5"},
        {0x23, "LPDDR5"}
    };

    if (t >= 1 && t <= 20) {
        return low_types[t];
    }

    for (
        size_t i = 0;
        i < sizeof(high_types) / sizeof(high_types[0]);
        i++
    ) {
        if (high_types[i].code == t) {
            return high_types[i].name;
        }
    }

    return NULL;
}
static int ram_type_via_dmidecode(
    char *out,
    size_t size
) {
    if (!out || size == 0) return 0;

    FILE *fp = popen(
        "dmidecode -t 17 2>/dev/null",
        "r"
    );

    if (!fp) return 0;

    char line[256];
    int found = 0;

    while (fgets(line, sizeof(line), fp)) {
        char *p = strstr(line, "Type:");

        if (p && !strstr(line, "Type Detail")) {
            p += 5;

            while (*p == ' ' || *p == '\t') {
                p++;
            }

            p[strcspn(p, "\n")] = '\0';

            if (*p &&
                strcmp(p, "Unknown") != 0) {

                snprintf(
                    out,
                    size,
                    "%s",
                    p
                );

                found = 1;
                break;
            }
        }
    }

    pclose(fp);

    return found;
}
static void get_ram_type(char *out, size_t size) {
    set_default(out, size);
    if (!out || size == 0) return;

    /*
     * Try reading the DMI table directly first.
     * This avoids launching dmidecode on every run
     * when the installed capability already allows access.
     */
    FILE *fp = fopen(
        "/sys/firmware/dmi/tables/DMI",
        "rb"
    );

    if (fp) {
        unsigned char *buf = NULL;
        size_t capacity = 0;
        size_t n = 0;

        unsigned char chunk[8192];
        size_t got;

        while (
            (got = fread(
                chunk,
                1,
                sizeof(chunk),
                fp
            )) > 0
        ) {
            if (n + got > capacity) {
                size_t new_capacity =
                    capacity ? capacity * 2 : 8192;

                while (new_capacity < n + got) {
                    new_capacity *= 2;
                }

                unsigned char *tmp =
                    realloc(buf, new_capacity);

                if (!tmp) {
                    free(buf);
                    fclose(fp);
                    return;
                }

                buf = tmp;
                capacity = new_capacity;
            }

            memcpy(
                buf + n,
                chunk,
                got
            );

            n += got;
        }

        fclose(fp);

        const char *found = NULL;
        size_t offset = 0;

        while (offset + 4 <= n) {
            uint8_t type = buf[offset];
            uint8_t length = buf[offset + 1];

            if (length < 4 ||
                offset + length > n) {
                break;
            }

            /*
             * SMBIOS Type 17:
             * Memory Device
             * Type field is at offset 0x12.
             */
            if (type == 17 &&
                length > 0x12) {

                const char *name =
                    mem_type_name(
                        buf[offset + 0x12]
                    );

                if (name &&
                    strcmp(name, "Unknown") != 0) {

                    found = name;
                    break;
                }
            }

            if (type == 127) {
                break;
            }

            size_t str_off =
                offset + length;

            int terminated = 0;

            while (str_off + 1 < n) {
                if (
                    buf[str_off] == 0 &&
                    buf[str_off + 1] == 0
                ) {
                    terminated = 1;
                    break;
                }

                str_off++;
            }

            if (!terminated) {
                break;
            }

            offset = str_off + 2;
        }

        if (found) {
            snprintf(
                out,
                size,
                "%s",
                found
            );

            free(buf);
            return;
        }

        free(buf);
    }

    /*
     * Fallback for systems where direct DMI access
     * is unavailable.
     */
    (void)ram_type_via_dmidecode(out, size);
}

void sf_collect_ram_fields(SystemData *data) {
    get_ram_info(data->ram_total, sizeof(data->ram_total));
    get_ram_type(data->ram_type, sizeof(data->ram_type));
}
