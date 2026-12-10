#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <limits.h>
#include <ctype.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <pwd.h>
#endif
#include <curl/curl.h>
#include "sysinfo.h"
#include "config.h"

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif
#ifndef HOST_NAME_MAX
#define HOST_NAME_MAX 256
#endif

struct membuf { char *data; size_t size; };
typedef struct { const char *key, *label, *value; int optional; } Field;
typedef struct { const char *label, *value; } InfoLine;

static size_t curl_write_cb(void *contents, size_t size, size_t nmemb, void *userp) {
    if (size && nmemb > SIZE_MAX / size) return 0;
    size_t received = size * nmemb;
    struct membuf *mem = userp;
    if (received > SIZE_MAX - mem->size - 1) return 0;
    char *next = realloc(mem->data, mem->size + received + 1);
    if (!next) return 0;
    mem->data = next;
    memcpy(mem->data + mem->size, contents, received);
    mem->size += received;
    mem->data[mem->size] = '\0';
    return received;
}

static int parse_owner_repo(const char *url, char *owner, size_t osz,
                            char *repo, size_t rsz) {
    const char *p = strstr(url, "github.com/");
    if (!p) return 0;
    p += strlen("github.com/");
    const char *slash = strchr(p, '/');
    if (!slash) return 0;
    size_t olen = (size_t)(slash - p);
    const char *start = slash + 1;
    const char *end = strstr(start, ".git");
    size_t rlen = end ? (size_t)(end - start) : strlen(start);
    if (!olen || olen >= osz || !rlen || rlen >= rsz) return 0;
    (void)snprintf(owner, osz, "%.*s", (int)olen, p);
    (void)snprintf(repo, rsz, "%.*s", (int)rlen, start);
    return 1;
}

static int extract_json_sha(const char *json, char *out, size_t size) {
    const char *p = strstr(json, "\"sha\"");
    if (!p || !size) return 0;
    p = strchr(p, ':');
    if (!p) return 0;
    p++;
    while (*p == ' ' || *p == '\t' || *p == '"') p++;
    size_t n = 0;
    while (p[n] && p[n] != '"' && n + 1 < size) {
        out[n] = p[n];
        n++;
    }
    out[n] = '\0';
    return n != 0;
}

static int fetch_latest_sha(char *out, size_t size) {
    char owner[128], repo[128], url[320];
    if (!parse_owner_repo(SF_REPO_URL, owner, sizeof(owner), repo, sizeof(repo))) return 0;
    int n = snprintf(url, sizeof(url), "https://api.github.com/repos/%s/%s/commits/main", owner, repo);
    if (n < 0 || (size_t)n >= sizeof(url)) return 0;
    CURL *curl = curl_easy_init();
    if (!curl) return 0;
    struct membuf mem = { malloc(1), 0 };
    if (!mem.data) { curl_easy_cleanup(curl); return 0; }
    mem.data[0] = '\0';
    (void)curl_easy_setopt(curl, CURLOPT_URL, url);
    (void)curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, curl_write_cb);
    (void)curl_easy_setopt(curl, CURLOPT_WRITEDATA, &mem);
    (void)curl_easy_setopt(curl, CURLOPT_USERAGENT, "SmartFetch/" SF_SEMVER);
    (void)curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 3L);
    (void)curl_easy_setopt(curl, CURLOPT_TIMEOUT, 5L);
    (void)curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
#if LIBCURL_VERSION_NUM >= 0x075500
    (void)curl_easy_setopt(curl, CURLOPT_PROTOCOLS_STR, "https");
#else
    (void)curl_easy_setopt(curl, CURLOPT_PROTOCOLS, CURLPROTO_HTTPS);
#endif
    CURLcode result = curl_easy_perform(curl);
    long status = 0;
    (void)curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    curl_easy_cleanup(curl);
    int ok = result == CURLE_OK && status == 200 && extract_json_sha(mem.data, out, size);
    free(mem.data);
    return ok;
}

static void get_exe_dir(char *out, size_t size) {
    if (!out || !size) return;
    out[0] = '\0';
#ifdef _WIN32
    DWORD n = GetModuleFileNameA(NULL, out, (DWORD)size);
    if (!n || (size_t)n >= size) { out[0] = '\0'; return; }
    char *slash = strrchr(out, '\\');
    if (!slash) slash = strrchr(out, '/');
    if (slash) slash[1] = '\0'; else out[0] = '\0';
#else
    ssize_t n = readlink("/proc/self/exe", out, size - 1);
    if (n <= 0 || (size_t)n >= size) { out[0] = '\0'; return; }
    out[n] = '\0';
    char *slash = strrchr(out, '/');
    if (slash) slash[1] = '\0'; else out[0] = '\0';
#endif
}

static size_t visible_len(const char *s) {
    size_t n = 0;
    while (*s) {
        if ((unsigned char)*s == 0x1b && s[1] == '[') {
            s += 2;
            while (*s && *s != 'm') s++;
            if (*s == 'm') s++;
        } else { n++; s++; }
    }
    return n;
}

static void print_safe_text(const char *s, int colors) {
    if (colors) { fputs(s, stdout); return; }
    while (*s) {
        if ((unsigned char)*s == 0x1b && s[1] == '[') {
            s += 2;
            while (*s && *s != 'm') s++;
            if (*s == 'm') s++;
        } else putchar((unsigned char)*s++);
    }
}

static FILE *try_ascii(const char *dir, const char *file) {
    char path[PATH_MAX];
    int n = snprintf(path, sizeof(path), "%s/%s", dir, file);
    if (n < 0 || (size_t)n >= sizeof(path)) return NULL;
    return fopen(path, "r");
}
static FILE *open_ascii(const char *exe, const char *file) {
    FILE *fp = try_ascii(SF_DATA_DIR "/Ascii_art", file);
    if (!fp) fp = try_ascii(exe, file);
    if (!fp) fp = try_ascii("Ascii_art", file);
    return fp;
}

static int has_text(const char *s, const char *needle) {
    if (!s || !needle) return 0;
    size_t n = strlen(needle);
    for (; *s; s++) {
        size_t i = 0;
        while (i < n && s[i] &&
               tolower((unsigned char)s[i]) == tolower((unsigned char)needle[i])) i++;
        if (i == n) return 1;
    }
    return 0;
}
static int has_token(const char *list, const char *token) {
    if (!list || !token) return 0;
    size_t n = strlen(token);
    while (*list) {
        while (*list && (isspace((unsigned char)*list) || *list == ',')) list++;
        const char *start = list;
        while (*list && !isspace((unsigned char)*list) && *list != ',') list++;
        if ((size_t)(list - start) == n && strncmp(start, token, n) == 0) return 1;
    }
    return 0;
}

static const char *pick_ascii_name(const SystemData *d) {
    static const struct { const char *id, *name, *file; } map[] = {
        {"opensuse","openSUSE","opensuse_ascii.txt"},{"suse","SUSE","opensuse_ascii.txt"},
        {"nixos","NixOS","nixos_ascii.txt"},{"gentoo","Gentoo","gentoo_ascii.txt"},
        {"manjaro","Manjaro","manjaro_ascii.txt"},{"pop","Pop!_OS","popos_ascii.txt"},
        {"pop_os","Pop!_OS","popos_ascii.txt"},{"kali","Kali","kali_ascii.txt"},
        {"alpine","Alpine","alpine_ascii.txt"},{"macos","macOS","macos_ascii.txt"},
        {"darwin","Darwin","macos_ascii.txt"},{"freebsd","FreeBSD","freebsd_ascii.txt"},
        {"cachyos","CachyOS","cashyos_ascii.txt"},{"endeavouros","EndeavourOS","endeavouros_ascii.txt"},
        {"arch","Arch","arch_ascii.txt"},{"fedora","Fedora","fedora_ascii.txt"},
        {"linuxmint","Linux Mint","linuxmint_ascii.txt"},{"ubuntu","Ubuntu","ubuntu_ascii.txt"},
        {"debian","Debian","debian_ascii.txt"},{"windows","Windows","windows_ascii.txt"}
    };
    for (size_t i = 0; i < sizeof(map)/sizeof(map[0]); i++)
        if (has_token(d->os_id, map[i].id)) return map[i].file;
    for (size_t i = 0; i < sizeof(map)/sizeof(map[0]); i++)
        if (has_text(d->os_name, map[i].name)) return map[i].file;
    for (size_t i = 0; i < sizeof(map)/sizeof(map[0]); i++)
        if (has_token(d->os_like, map[i].id)) return map[i].file;
    return "default_ascii.txt";
}

static const char *logo_file(const char *name, const SystemData *d) {
    if (!name || strcmp(name, "auto") == 0) return pick_ascii_name(d);
    if (strcmp(name,"cachyos")==0) return "cashyos_ascii.txt";
    if (strcmp(name,"endeavouros")==0) return "endeavouros_ascii.txt";
    if (strcmp(name,"linuxmint")==0) return "linuxmint_ascii.txt";
    if (strcmp(name,"popos")==0) return "popos_ascii.txt";
    if (strcmp(name,"arch")==0) return "arch_ascii.txt";
    if (strcmp(name,"debian")==0) return "debian_ascii.txt";
    if (strcmp(name,"fedora")==0) return "fedora_ascii.txt";
    if (strcmp(name,"ubuntu")==0) return "ubuntu_ascii.txt";
    if (strcmp(name,"windows")==0) return "windows_ascii.txt";
    if (strcmp(name,"opensuse")==0) return "opensuse_ascii.txt";
    if (strcmp(name,"nixos")==0) return "nixos_ascii.txt";
    if (strcmp(name,"gentoo")==0) return "gentoo_ascii.txt";
    if (strcmp(name,"manjaro")==0) return "manjaro_ascii.txt";
    if (strcmp(name,"kali")==0) return "kali_ascii.txt";
    if (strcmp(name,"alpine")==0) return "alpine_ascii.txt";
    if (strcmp(name,"macos")==0) return "macos_ascii.txt";
    if (strcmp(name,"freebsd")==0) return "freebsd_ascii.txt";
    return "default_ascii.txt";
}

static void identity(const char **user, char *host, size_t hsize) {
#ifdef _WIN32
    static char name[256];
    DWORD n = (DWORD)sizeof(name);
    const char *env = getenv("USERNAME");
    *user = GetUserNameA(name, &n) ? name : ((env && *env) ? env : "user");
    n = (DWORD)hsize;
    if (!GetComputerNameA(host, &n)) {
        env = getenv("COMPUTERNAME");
        (void)snprintf(host, hsize, "%s", (env && *env) ? env : "smartfetch");
    }
#else
    struct passwd *pw = getpwuid(getuid());
    const char *env = getenv("USER");
    *user = (pw && pw->pw_name) ? pw->pw_name : ((env && *env) ? env : "user");
    if (gethostname(host, hsize) != 0) (void)snprintf(host, hsize, "smartfetch");
    host[hsize - 1] = '\0';
#endif
}

static void add_line(InfoLine **lines, size_t *count, size_t *capacity,
                     const char *label, const char *value) {
    if (*count == *capacity) {
        size_t next_capacity = *capacity ? *capacity * 2 : 8;
        if (next_capacity > SIZE_MAX / sizeof(**lines)) return;
        InfoLine *next = realloc(*lines, next_capacity * sizeof(**lines));
        if (!next) return;
        *lines = next; *capacity = next_capacity;
    }
    (*lines)[*count].label = label;
    (*lines)[*count].value = value;
    (*count)++;
}

static void show_field(const char *label, const char *value, int colors) {
    if (colors) printf("\033[1;32m%-12s:\033[0m ", label);
    else printf("%-12s: ", label);
    print_safe_text(value, colors);
}

static void render_body(FILE *art, const InfoLine *lines, size_t count,
                        const char *user, const char *host, int colors) {
    char art_line[512];
    size_t row = 0;
    for (;;) {
        char *got = art ? fgets(art_line, sizeof(art_line), art) : NULL;
        if (got) art_line[strcspn(art_line, "\r\n")] = '\0';
        if (!got && row >= count + 2) break;
        if (got) {
            print_safe_text(art_line, colors);
            size_t width = visible_len(art_line);
            if (width < SF_ASCII_WIDTH)
                for (size_t i = width; i < SF_ASCII_WIDTH; i++) putchar(' ');
            putchar(' ');
        } else if (art && row < count + 2) {
            for (size_t i = 0; i <= SF_ASCII_WIDTH; i++) putchar(' ');
        }

        if (row == 0) {
            if (colors) printf("\033[1;36m%s\033[0m@\033[1;36m%s\033[0m", user, host);
            else printf("%s@%s", user, host);
        } else if (row == 1) {
            size_t n = strlen(user) + strlen(host) + 1;
            if (n > 127) n = 127;
            for (size_t i = 0; i < n; i++) putchar('-');
        } else if (row - 2 < count) {
            show_field(lines[row - 2].label, lines[row - 2].value, colors);
        }
        putchar('\n');
        row++;
    }
}

static const Field *find_field(const Field *fields, size_t n, const char *key) {
    for (size_t i = 0; i < n; i++)
        if (strcmp(fields[i].key, key) == 0) return &fields[i];
    return NULL;
}

void render_ui(const SystemData *d, const SfConfig *cfg) {
    if (!d || !cfg) return;
    char ram[128];
    if (strcmp(d->ram_type, "N/A") == 0)
        (void)snprintf(ram, sizeof(ram), "%s", d->ram_total);
    else
        (void)snprintf(ram, sizeof(ram), "%.82s (%.32s)", d->ram_total, d->ram_type);

    const Field fields[] = {
        {"os","OS",d->os_name,0},{"kernel","Kernel",d->kernel,0},
        {"uptime","Uptime",d->os_uptime,0},{"os_age","OS Age",d->os_age,0},
        {"cpu","CPU",d->cpu_name,0},{"cpu_temp","CPU Temp",d->cpu_temp,0},
        {"ram","RAM",ram,0},{"storage","Storage",d->storage_info,0},
        {"display","Display",d->screen_info,0},{"gpu","GPU",d->gpu_type,0},
        {"shell","Shell",d->shell_info,0},{"flatpak","Flatpak",d->flatpak_count,0},
        {"de_wm","DE / WM",d->desktop,1},{"session","Session",d->session_type,1},
        {"terminal","Terminal",d->terminal,1},{"terminal_font","Terminal Font",d->terminal_font,1},
        {"battery","Battery",d->battery,1},{"host","Host",d->host,0},
        {"model","Model",d->model,0},{"network","Local IP",d->local_ip,0},
        {"interface","Interface",d->network_interface,0},{"nix","Nix",d->nix_count,1},
        {"snap","Snap",d->snap_count,1},{"brew","Homebrew",d->brew_count,1},
        {"cargo","Cargo",d->cargo_count,1}
    };
    InfoLine *lines = NULL;
    size_t count = 0, capacity = 0;
    char order[sizeof(cfg->show)];
    (void)snprintf(order, sizeof(order), "%s", cfg->show);
    char *key = strtok(order, ",");
    while (key) {
        while (*key == ' ' || *key == '\t') key++;
        size_t len = strlen(key);
        while (len && (key[len-1] == ' ' || key[len-1] == '\t')) key[--len] = '\0';
        const Field *f = find_field(fields, sizeof(fields)/sizeof(fields[0]), key);
        if (f && !(f->optional && f->value[0] == '\0') &&
            !(strcmp(f->key, "battery") == 0 && !d->battery_present))
            add_line(&lines, &count, &capacity, f->label, f->value);
        key = strtok(NULL, ",");
    }

    char exe[PATH_MAX];
    get_exe_dir(exe, sizeof(exe));
    FILE *art = cfg->ascii ? open_ascii(exe, logo_file(cfg->logo, d)) : NULL;
    const char *user = NULL;
    char host[HOST_NAME_MAX];
    identity(&user, host, sizeof(host));
    putchar('\n');
    render_body(art, lines, count, user, host, cfg->colors);
    if (art) fclose(art);
    free(lines);
    if (cfg->colors) { putchar('\n'); print_color_palette(); }
    putchar('\n');
}

static void json_string(const char *s) {
    putchar('"');
    while (*s) {
        unsigned char c = (unsigned char)*s;
        if (c == 0x1b && s[1] == '[') {
            s += 2;
            while (*s && *s != 'm') s++;
            if (*s == 'm') s++;
            continue;
        }
        switch (c) {
            case '"': fputs("\\\"", stdout); break;
            case '\\': fputs("\\\\", stdout); break;
            case '\b': fputs("\\b", stdout); break;
            case '\f': fputs("\\f", stdout); break;
            case '\n': fputs("\\n", stdout); break;
            case '\r': fputs("\\r", stdout); break;
            case '\t': fputs("\\t", stdout); break;
            default: if (c < 0x20) printf("\\u%04x", c); else putchar(c);
        }
        s++;
    }
    putchar('"');
}

void sf_print_json(const SystemData *d) {
    if (!d) return;
#define JSON_FIELD(key, value, comma) do { printf("  \"" key "\": "); json_string(value); puts(comma ? "," : ""); } while (0)
    puts("{");
    JSON_FIELD("version", SF_SEMVER, 1);
    JSON_FIELD("os", d->os_name, 1);
    JSON_FIELD("os_id", d->os_id, 1);
    JSON_FIELD("os_like", d->os_like, 1);
    JSON_FIELD("kernel", d->kernel, 1);
    JSON_FIELD("uptime", d->os_uptime, 1);
    JSON_FIELD("os_age", d->os_age, 1);
    JSON_FIELD("cpu", d->cpu_name, 1);
    JSON_FIELD("cpu_temp", d->cpu_temp, 1);
    JSON_FIELD("ram", d->ram_total, 1);
    JSON_FIELD("ram_type", d->ram_type, 1);
    JSON_FIELD("storage", d->storage_info, 1);
    JSON_FIELD("display", d->screen_info, 1);
    JSON_FIELD("gpu", d->gpu_type, 1);
    JSON_FIELD("shell", d->shell_info, 1);
    JSON_FIELD("flatpak", d->flatpak_count, 1);
    JSON_FIELD("desktop", d->desktop, 1);
    JSON_FIELD("session_type", d->session_type, 1);
    JSON_FIELD("terminal", d->terminal, 1);
    JSON_FIELD("terminal_font", d->terminal_font, 1);
    printf("  \"battery\": ");
    if (d->battery_present) json_string(d->battery); else fputs("null", stdout);
    puts(",");
    JSON_FIELD("host", d->host, 1);
    JSON_FIELD("model", d->model, 1);
    JSON_FIELD("local_ip", d->local_ip, 1);
    JSON_FIELD("network_interface", d->network_interface, 1);
    JSON_FIELD("package_manager", d->pkg_manager, 1);
    JSON_FIELD("package_total", d->pkgs_total, 1);
    JSON_FIELD("nix", d->nix_count, 1);
    JSON_FIELD("snap", d->snap_count, 1);
    JSON_FIELD("brew", d->brew_count, 1);
    JSON_FIELD("cargo", d->cargo_count, 0);
    puts("}");
#undef JSON_FIELD
}

void print_color_palette(void) {
    printf("   ");
    for (int i = 0; i < 8; i++) printf("\033[4%dm   \033[0m", i);
    printf("\n   ");
    for (int i = 0; i < 8; i++) printf("\033[10%dm   \033[0m", i);
    putchar('\n');
}

void print_version(void) {
    printf("SmartFetch %s", SF_SEMVER);
    if (strcmp(SF_GIT_HASH, "unknown") != 0 && SF_GIT_HASH[0] != '\0')
        printf(" (%s)", SF_GIT_HASH);
    putchar('\n');
}

void print_help(void) {
    print_version();
    puts("A fast, lightweight system information tool written in C.\n");
    puts("Usage: sfetch [options]\n");
    puts("  -h, --help          Show this help message");
    puts("      --version       Show version information");
    puts("  -u, --update        Check for upstream updates");
    puts("      --no-color      Disable terminal colors");
    puts("      --no-ascii      Hide the distribution logo");
    puts("      --logo NAME     Force a distro logo");
    puts("      --json          Print all collected data as JSON");
    puts("      --config PATH   Use a custom configuration file");
}

void check_for_update(void) {
    if (strcmp(SF_GIT_HASH, "unknown") == 0 || SF_GIT_HASH[0] == '\0') {
        puts("This is a source-archive/release build without a Git commit ID.");
        printf("Installed semantic version: %s\n", SF_SEMVER);
        puts("Commit-level update comparison is unavailable for this build.");
        printf("See %s for releases and update instructions.\n", SF_REPO_URL);
        return;
    }
    char latest[64] = "";
    if (!fetch_latest_sha(latest, sizeof(latest))) {
        puts("Could not check for updates. Verify your network connection.");
        return;
    }
    if (strncmp(latest, SF_GIT_HASH, strlen(SF_GIT_HASH)) == 0) {
        printf("SmartFetch is up to date (%s, %s).\n", SF_SEMVER, SF_GIT_HASH);
    } else {
        printf("A newer commit is available.\nInstalled: %s (%s)\nLatest:    %.7s\n",
               SF_SEMVER, SF_GIT_HASH, latest);
        puts("\nTo update a Git checkout, run:\n  git pull origin main\n  make && sudo make install");
    }
}
