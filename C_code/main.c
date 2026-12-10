#include <stdio.h>
#include <string.h>
#include "sysinfo.h"
#include "config.h"

int main(int argc, char *argv[]) {
    SfConfig config;
    sf_config_defaults(&config);

    const char *config_path = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--config") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Option --config requires a path.\n");
                print_help();
                return 2;
            }
            config_path = argv[++i];
        } else if (strncmp(argv[i], "--config=", 9) == 0) {
            config_path = argv[i] + 9;
        }
    }
    char default_path[1024];
    if (!config_path) {
        sf_config_default_path(default_path, sizeof(default_path));
        config_path = default_path;
    }
    (void)sf_config_load(&config, config_path);

    int help = 0, version = 0, update = 0, json = 0;
    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (strcmp(arg, "--help") == 0 || strcmp(arg, "-h") == 0) help = 1;
        else if (strcmp(arg, "--version") == 0) version = 1;
        else if (strcmp(arg, "--update") == 0 || strcmp(arg, "-u") == 0) update = 1;
        else if (strcmp(arg, "--no-color") == 0) config.colors = 0;
        else if (strcmp(arg, "--no-ascii") == 0) config.ascii = 0;
        else if (strcmp(arg, "--json") == 0) json = 1;
        else if (strcmp(arg, "--config") == 0) i++;
        else if (strncmp(arg, "--config=", 9) == 0) { /* preloaded above */ }
        else if (strcmp(arg, "--logo") == 0) {
            if (i + 1 >= argc || !sf_logo_name_valid(argv[i + 1])) {
                fprintf(stderr, "Option --logo requires a supported logo name.\n");
                print_help();
                return 2;
            }
            (void)snprintf(config.logo, sizeof(config.logo), "%s", argv[++i]);
        } else {
            fprintf(stderr, "Unknown option: %s\n\n", arg);
            print_help();
            return 1;
        }
    }
    if (help) { print_help(); return 0; }
    if (version) { print_version(); return 0; }
    if (update) { check_for_update(); return 0; }

    SystemData data;
    collect_system_data(&data);
    if (json) sf_print_json(&data);
    else render_ui(&data, &config);
    return 0;
}
