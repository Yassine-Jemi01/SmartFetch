#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include "config.h"

static const char *const logo_names[] = {
    "auto", "arch", "cachyos", "endeavouros", "debian", "fedora",
    "linuxmint", "ubuntu", "windows", "opensuse", "nixos", "gentoo",
    "manjaro", "popos", "kali", "alpine", "macos", "freebsd"
};

static char *trim(char *value) {
    while (*value && isspace((unsigned char)*value)) value++;
    size_t len = strlen(value);
    while (len && isspace((unsigned char)value[len - 1])) value[--len] = '\0';
    return value;
}
static int parse_bool(const char *value, int *out) {
    if (strcmp(value, "true") == 0 || strcmp(value, "yes") == 0 ||
        strcmp(value, "1") == 0 || strcmp(value, "on") == 0) {
        *out = 1; return 1;
    }
    if (strcmp(value, "false") == 0 || strcmp(value, "no") == 0 ||
        strcmp(value, "0") == 0 || strcmp(value, "off") == 0) {
        *out = 0; return 1;
    }
    return 0;
}
int sf_logo_name_valid(const char *name) {
    if (!name) return 0;
    for (size_t i = 0; i < sizeof(logo_names)/sizeof(logo_names[0]); i++)
        if (strcmp(name, logo_names[i]) == 0) return 1;
    return 0;
}
void sf_config_defaults(SfConfig *config) {
    if (!config) return;
    (void)snprintf(config->show, sizeof(config->show),
        "os,kernel,uptime,os_age,cpu,cpu_temp,ram,storage,display,gpu,shell,flatpak,de_wm,session,terminal,terminal_font,battery,host,model,network,interface,nix,snap,brew,cargo");
    (void)snprintf(config->logo, sizeof(config->logo), "auto");
    config->colors = 1;
    config->ascii = 1;
}
void sf_config_default_path(char *out, size_t size) {
    if (!out || !size) return;
#ifdef _WIN32
    const char *base = getenv("APPDATA");
    if (!base || !*base) base = ".";
    (void)snprintf(out, size, "%s\\smartfetch\\config", base);
#else
    const char *xdg = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");
    if (xdg && xdg[0] == '/') (void)snprintf(out, size, "%s/smartfetch/config", xdg);
    else if (home && *home) (void)snprintf(out, size, "%s/.config/smartfetch/config", home);
    else out[0] = '\0';
#endif
}
int sf_config_load(SfConfig *config, const char *path) {
    if (!config || !path || !*path) return 0;
    FILE *fp = fopen(path, "r");
    if (!fp) {
        if (errno != ENOENT)
            fprintf(stderr, "SmartFetch: cannot read config '%s'; using defaults.\n", path);
        return 0;
    }
    SfConfig parsed;
    sf_config_defaults(&parsed);
    char line[1200];
    unsigned int line_number = 0;
    int invalid = 0;
    while (fgets(line, sizeof(line), fp)) {
        line_number++;
        if (!strchr(line, '\n') && !feof(fp)) { invalid = 1; break; }
        char *comment = strchr(line, '#');
        if (comment) *comment = '\0';
        char *entry = trim(line);
        if (!*entry) continue;
        char *equals = strchr(entry, '=');
        if (!equals) { invalid = 1; break; }
        *equals = '\0';
        char *key = trim(entry);
        char *value = trim(equals + 1);
        if (!*key || !*value) { invalid = 1; break; }
        if (strcmp(key, "show") == 0) {
            if (strlen(value) >= sizeof(parsed.show)) { invalid = 1; break; }
            (void)snprintf(parsed.show, sizeof(parsed.show), "%s", value);
        } else if (strcmp(key, "logo") == 0) {
            if (!sf_logo_name_valid(value) || strlen(value) >= sizeof(parsed.logo)) {
                invalid = 1; break;
            }
            (void)snprintf(parsed.logo, sizeof(parsed.logo), "%s", value);
        } else if (strcmp(key, "colors") == 0) {
            if (!parse_bool(value, &parsed.colors)) { invalid = 1; break; }
        } else if (strcmp(key, "ascii") == 0) {
            if (!parse_bool(value, &parsed.ascii)) { invalid = 1; break; }
        } else { invalid = 1; break; }
    }
    fclose(fp);
    if (invalid) {
        sf_config_defaults(config);
        fprintf(stderr, "SmartFetch: invalid config '%s' near line %u; using defaults.\n",
                path, line_number);
        return -1;
    }
    *config = parsed;
    return 1;
}
