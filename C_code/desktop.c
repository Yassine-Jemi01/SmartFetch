#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sysinfo.h"
#include "collect.h"

static const char *first_env(const char *a, const char *b) {
    const char *value = getenv(a);
    if (value && value[0] != '\0') return value;
    if (b) {
        value = getenv(b);
        if (value && value[0] != '\0') return value;
    }
    return NULL;
}

void sf_collect_desktop_fields(SystemData *data) {
    const char *wm = NULL;
    if (getenv("HYPRLAND_INSTANCE_SIGNATURE")) wm = "Hyprland";
    else if (getenv("SWAYSOCK")) wm = "Sway";
    else if (getenv("WAYFIRE_SOCKET")) wm = "Wayfire";
    else if (getenv("I3SOCK")) wm = "i3";
    else if (getenv("LABWC_PID")) wm = "labwc";
    else if (getenv("OPENBOX_PID")) wm = "Openbox";

    const char *de = first_env("XDG_CURRENT_DESKTOP", "DESKTOP_SESSION");
    if (de && (strstr(de, "GNOME") || strstr(de, "gnome"))) de = "GNOME";
    else if (de && (strstr(de, "KDE") || strstr(de, "Plasma") || strstr(de, "plasma"))) de = "KDE Plasma";
    else if (de && strstr(de, "XFCE")) de = "Xfce";
    else if (de && strstr(de, "Cinnamon")) de = "Cinnamon";
    else if (de && strstr(de, "MATE")) de = "MATE";
    else if (de && (strstr(de, "LXQt") || strstr(de, "lxqt"))) de = "LXQt";
    else if (de && strstr(de, "COSMIC")) de = "COSMIC";

    if (de && wm) snprintf(data->desktop, sizeof(data->desktop), "%s (%s)", de, wm);
    else if (de) snprintf(data->desktop, sizeof(data->desktop), "%s", de);
    else if (wm) snprintf(data->desktop, sizeof(data->desktop), "%s", wm);
    else data->desktop[0] = '\0';

    const char *session = first_env("XDG_SESSION_TYPE", NULL);
    if (!session) {
        if (getenv("WAYLAND_DISPLAY")) session = "wayland";
        else if (getenv("DISPLAY")) session = "x11";
    }
    if (session) {
        snprintf(data->session_type, sizeof(data->session_type), "%s",
                 (strcmp(session, "wayland") == 0) ? "Wayland" :
                 (strcmp(session, "x11") == 0) ? "X11" : session);
    } else {
        data->session_type[0] = '\0';
    }

    const char *term = first_env("TERM_PROGRAM", NULL);
    if (!term && getenv("KITTY_WINDOW_ID")) term = "Kitty";
    if (!term && getenv("GHOSTTY_RESOURCES_DIR")) term = "Ghostty";
    if (!term && getenv("WT_SESSION")) term = "Windows Terminal";
    if (!term && getenv("KONSOLE_VERSION")) term = "Konsole";
    if (!term && getenv("VTE_VERSION")) term = "VTE terminal";
    if (!term && getenv("TERM")) term = getenv("TERM");
    if (term) snprintf(data->terminal, sizeof(data->terminal), "%s", term);
    else data->terminal[0] = '\0';

    const char *font = first_env("KITTY_FONT_FAMILY", "GHOSTTY_FONT_FAMILY");
    if (!font) font = first_env("TERM_FONT", "TERMINAL_FONT");
    if (font) snprintf(data->terminal_font, sizeof(data->terminal_font), "%s", font);
    else data->terminal_font[0] = '\0';
}
