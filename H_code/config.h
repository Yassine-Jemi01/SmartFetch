#ifndef CONFIG_H
#define CONFIG_H

#include <stddef.h>
#include "sysinfo.h"

void sf_config_defaults(SfConfig *config);
void sf_config_default_path(char *out, size_t size);
int sf_config_load(SfConfig *config, const char *path);
int sf_logo_name_valid(const char *name);

#endif
