#ifndef SYSINFO_H
#define SYSINFO_H

#include <stddef.h>

#define SF_SEMVER "1.1.0"
#ifndef SF_GIT_HASH
#define SF_GIT_HASH "unknown"
#endif
#define SF_VERSION SF_SEMVER
#define SF_LINE_WIDTH 512
#define SF_ASCII_WIDTH 45
#define SF_REPO_URL "https://github.com/Yassine-Jemi01/SmartFetch.git"
#define SF_DATA_DIR "/usr/share/smartfetch"

typedef struct {
    char os_name[128];
    char os_id[64];
    char os_like[128];
    char kernel[128];
    char shell_info[64];
    char cpu_name[160];
    char cpu_temp[32];
    char ram_total[64];
    char ram_type[32];
    char gpu_type[160];
    char storage_info[512];
    char screen_info[128];
    char os_age[64];
    char os_uptime[96];
    char pkg_manager[64];
    char flatpak_count[32];
    char pkgs_total[64];
    char desktop[96];
    char session_type[32];
    char terminal[96];
    char terminal_font[96];
    char battery[96];
    char host[128];
    char model[160];
    char local_ip[64];
    char network_interface[64];
    char nix_count[32];
    char snap_count[32];
    char brew_count[32];
    char cargo_count[32];
    int battery_present;
} SystemData;

typedef struct {
    char show[1024];
    char logo[64];
    int colors;
    int ascii;
} SfConfig;

void collect_system_data(SystemData *data);
void render_ui(const SystemData *data, const SfConfig *config);
void print_help(void);
void print_version(void);
void check_for_update(void);
void print_color_palette(void);
void make_progress_bar(char *out, size_t size, double percentage, int width);
void sf_print_json(const SystemData *data);

#endif
