#include <stdio.h>
#include <string.h>
#include "os_detect.h"
#include "sysinfo.h"
#include "collect.h"

void set_default(char *out, size_t size) {
    if (!out || size == 0) return;

    strncpy(out, "N/A", size - 1);
    out[size - 1] = '\0';
}

static void initialize_data(SystemData *data) {
#define SF_INIT_FIELD(field) set_default(data->field, sizeof(data->field))
    SF_INIT_FIELD(os_name);
    SF_INIT_FIELD(os_id);
    SF_INIT_FIELD(os_like);
    SF_INIT_FIELD(kernel);
    SF_INIT_FIELD(shell_info);
    SF_INIT_FIELD(cpu_name);
    SF_INIT_FIELD(cpu_temp);
    SF_INIT_FIELD(ram_total);
    SF_INIT_FIELD(ram_type);
    SF_INIT_FIELD(gpu_type);
    SF_INIT_FIELD(storage_info);
    SF_INIT_FIELD(screen_info);
    SF_INIT_FIELD(os_age);
    SF_INIT_FIELD(os_uptime);
    SF_INIT_FIELD(pkg_manager);
    SF_INIT_FIELD(flatpak_count);
    SF_INIT_FIELD(pkgs_total);
    SF_INIT_FIELD(desktop);
    SF_INIT_FIELD(session_type);
    SF_INIT_FIELD(terminal);
    SF_INIT_FIELD(terminal_font);
    SF_INIT_FIELD(battery);
    SF_INIT_FIELD(host);
    SF_INIT_FIELD(model);
    SF_INIT_FIELD(local_ip);
    SF_INIT_FIELD(network_interface);
#undef SF_INIT_FIELD
    data->nix_count[0] = '\0';
    data->snap_count[0] = '\0';
    data->brew_count[0] = '\0';
    data->cargo_count[0] = '\0';
    data->battery_present = 0;
}

void collect_system_data(SystemData *data) {
    if (!data) {
        return;
    }
    memset(data, 0, sizeof(*data));
    initialize_data(data);

#if defined(SF_OS_LINUX)
    sf_collect_system_fields(data);
    sf_collect_cpu_fields(data);
    sf_collect_ram_fields(data);
    sf_collect_disk_fields(data);
    sf_collect_display_fields(data);
    sf_collect_gpu_fields(data);
    sf_collect_package_fields(data);
    sf_collect_desktop_fields(data);
    sf_collect_network_fields(data);
    sf_collect_battery_fields(data);
#elif defined(SF_OS_BSD) || defined(SF_OS_MACOS)
    sf_collect_bsd_fields(data);
#endif
}
