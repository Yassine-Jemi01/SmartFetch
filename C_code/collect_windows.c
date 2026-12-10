#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "sysinfo.h"

static void default_value(char *out, size_t size) {
    if (out && size > 0) (void)snprintf(out, size, "N/A");
}

static void registry_string(const char *key_path, const char *value_name,
                            char *out, size_t size) {
    HKEY key;
    if (!out || size == 0) return;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, key_path, 0, KEY_READ, &key) != ERROR_SUCCESS) {
        return;
    }
    DWORD type = REG_SZ;
    DWORD bytes = (DWORD)size;
    LONG result = RegQueryValueExA(key, value_name, NULL, &type,
                                   (LPBYTE)out, &bytes);
    RegCloseKey(key);
    if (result != ERROR_SUCCESS || type != REG_SZ) return;
    out[size - 1] = '\0';
}

static void collect_uptime(char *out, size_t size) {
    ULONGLONG total_minutes = GetTickCount64() / 60000ULL;
    ULONGLONG days = total_minutes / 1440ULL;
    ULONGLONG hours = (total_minutes / 60ULL) % 24ULL;
    ULONGLONG minutes = total_minutes % 60ULL;
    if (days > 0) {
        (void)snprintf(out, size, "%llu day%s, %llu hour%s, %llu minute%s",
                       (unsigned long long)days, days == 1 ? "" : "s",
                       (unsigned long long)hours, hours == 1 ? "" : "s",
                       (unsigned long long)minutes, minutes == 1 ? "" : "s");
    } else {
        (void)snprintf(out, size, "%llu hour%s, %llu minute%s",
                       (unsigned long long)hours, hours == 1 ? "" : "s",
                       (unsigned long long)minutes, minutes == 1 ? "" : "s");
    }
}

void collect_system_data(SystemData *data) {
    if (!data) return;
    memset(data, 0, sizeof(*data));
#define SF_DEFAULT_FIELD(field) default_value(data->field, sizeof(data->field))
    SF_DEFAULT_FIELD(os_name); SF_DEFAULT_FIELD(os_id); SF_DEFAULT_FIELD(os_like);
    SF_DEFAULT_FIELD(kernel); SF_DEFAULT_FIELD(shell_info); SF_DEFAULT_FIELD(cpu_name);
    SF_DEFAULT_FIELD(cpu_temp); SF_DEFAULT_FIELD(ram_total); SF_DEFAULT_FIELD(ram_type);
    SF_DEFAULT_FIELD(gpu_type); SF_DEFAULT_FIELD(storage_info); SF_DEFAULT_FIELD(screen_info);
    SF_DEFAULT_FIELD(os_age); SF_DEFAULT_FIELD(os_uptime); SF_DEFAULT_FIELD(pkg_manager);
    SF_DEFAULT_FIELD(flatpak_count); SF_DEFAULT_FIELD(pkgs_total); SF_DEFAULT_FIELD(desktop);
    SF_DEFAULT_FIELD(session_type); SF_DEFAULT_FIELD(terminal); SF_DEFAULT_FIELD(terminal_font);
    SF_DEFAULT_FIELD(battery); SF_DEFAULT_FIELD(host); SF_DEFAULT_FIELD(model);
    SF_DEFAULT_FIELD(local_ip); SF_DEFAULT_FIELD(network_interface);
#undef SF_DEFAULT_FIELD
    data->nix_count[0] = '\0';
    data->snap_count[0] = '\0';
    data->brew_count[0] = '\0';
    data->cargo_count[0] = '\0';

    registry_string("SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
                    "ProductName", data->os_name, sizeof(data->os_name));
    registry_string("SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
                    "CurrentBuildNumber", data->kernel, sizeof(data->kernel));
    if (strcmp(data->kernel, "N/A") != 0) {
        char build[128];
        snprintf(build, sizeof(build), "NT build %s", data->kernel);
        snprintf(data->kernel, sizeof(data->kernel), "%s", build);
    }
    registry_string("HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
                    "ProcessorNameString", data->cpu_name, sizeof(data->cpu_name));

    MEMORYSTATUSEX memory;
    memory.dwLength = sizeof(memory);
    if (GlobalMemoryStatusEx(&memory)) {
        double total = (double)memory.ullTotalPhys / (1024.0 * 1024.0 * 1024.0);
        double free_memory = (double)memory.ullAvailPhys / (1024.0 * 1024.0 * 1024.0);
        double used = total - free_memory;
        (void)snprintf(data->ram_total, sizeof(data->ram_total),
                       "%.1fGi / %.1fGi (%.0f%%)", used, total,
                       (double)memory.dwMemoryLoad);
    }

    ULARGE_INTEGER free_available, total_bytes, total_free;
    if (GetDiskFreeSpaceExA("C:\\", &free_available, &total_bytes, &total_free)) {
        double total = (double)total_bytes.QuadPart / (1024.0 * 1024.0 * 1024.0);
        double free_space = (double)total_free.QuadPart / (1024.0 * 1024.0 * 1024.0);
        (void)snprintf(data->storage_info, sizeof(data->storage_info),
                       "C: %.1fG/%.1fG", total - free_space, total);
    }

    int width = GetSystemMetrics(SM_CXSCREEN);
    int height = GetSystemMetrics(SM_CYSCREEN);
    if (width > 0 && height > 0) {
        (void)snprintf(data->screen_info, sizeof(data->screen_info),
                       "%dx%d", width, height);
    }

    HKEY gpu_root;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE,
        "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}",
        0, KEY_READ, &gpu_root) == ERROR_SUCCESS) {
        char subkey[256];
        DWORD index = 0;
        DWORD name_length;
        while (1) {
            name_length = (DWORD)sizeof(subkey);
            if (RegEnumKeyExA(gpu_root, index++, subkey, &name_length,
                              NULL, NULL, NULL, NULL) != ERROR_SUCCESS) break;
            HKEY child;
            if (RegOpenKeyExA(gpu_root, subkey, 0, KEY_READ, &child) == ERROR_SUCCESS) {
                char description[160] = "";
                DWORD bytes = (DWORD)sizeof(description);
                DWORD type = REG_SZ;
                if (RegQueryValueExA(child, "DriverDesc", NULL, &type,
                                     (LPBYTE)description, &bytes) == ERROR_SUCCESS &&
                    description[0] != '\0') {
                    snprintf(data->gpu_type, sizeof(data->gpu_type), "%s", description);
                    RegCloseKey(child);
                    break;
                }
                RegCloseKey(child);
            }
        }
        RegCloseKey(gpu_root);
    }

    const char *shell = getenv("ComSpec");
    if (shell && shell[0] != '\0') {
        const char *base = strrchr(shell, '\\');
        snprintf(data->shell_info, sizeof(data->shell_info), "%s",
                 base ? base + 1 : shell);
    } else {
        snprintf(data->shell_info, sizeof(data->shell_info), "cmd.exe");
    }

    DWORD host_len = (DWORD)sizeof(data->host);
    if (!GetComputerNameA(data->host, &host_len)) {
        default_value(data->host, sizeof(data->host));
    }
    collect_uptime(data->os_uptime, sizeof(data->os_uptime));
}
