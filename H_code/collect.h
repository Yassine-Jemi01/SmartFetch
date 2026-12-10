#ifndef COLLECT_H
#define COLLECT_H

#include <stddef.h>
#include "sysinfo.h"

void set_default(char *out, size_t size);
void sf_collect_system_fields(SystemData *data);
void sf_collect_cpu_fields(SystemData *data);
void sf_collect_ram_fields(SystemData *data);
void sf_collect_disk_fields(SystemData *data);
void sf_collect_display_fields(SystemData *data);
void sf_collect_gpu_fields(SystemData *data);
void sf_collect_package_fields(SystemData *data);
void sf_collect_desktop_fields(SystemData *data);
void sf_collect_network_fields(SystemData *data);
void sf_collect_battery_fields(SystemData *data);
void sf_collect_bsd_fields(SystemData *data);

#endif
