<h1 align="center">SmartFetch</h1>
<p align="center">
  <img src="https://github.com/user-attachments/assets/2cc55b49-ffb5-4ddc-9e70-eefc43bf9135" alt="SmartFetch logo" width="260">
</p>

<p align="center">
  A lightweight system-information tool written in portable C11.
  A fast, low-dependency alternative to Neofetch.
</p>

<p align="center">
  <img src="https://img.shields.io/github/license/Yassine-Jemi01/SmartFetch?style=for-the-badge" alt="MIT license">
  <img src="https://img.shields.io/github/stars/Yassine-Jemi01/SmartFetch?style=for-the-badge" alt="GitHub stars">
  <img src="https://img.shields.io/github/actions/workflow/status/Yassine-Jemi01/SmartFetch/ci.yml?branch=main&style=for-the-badge" alt="CI status">
</p>

---

## Features

- Native C11 application with a small runtime footprint.
- Distribution-specific ASCII logos, selected from `ID` and `ID_LIKE` in `/etc/os-release`.
- Linux system details: OS, kernel, uptime, CPU and temperature, RAM and memory type, disk, display, GPU, shell and Flatpak count.
- Extra Linux details: desktop/window manager, Wayland/X11 session, terminal and detectable font, battery state, DMI host/model, local IPv4/interface, and detected Nix/Snap/Homebrew/Cargo counters.
- JSON output for scripts and status bars.
- Configurable field order, logo, colors and ASCII art.
- Windows build support through MinGW; basic FreeBSD, OpenBSD and macOS collectors.
- No heavy runtime dependencies. libcurl is used only for the online update checker.

## Preview

<!-- Screenshot placeholder: add docs/screenshots/default-output.png -->
![SmartFetch terminal output](docs/screenshots/default-output.png)

<!-- Screenshot placeholder: add docs/screenshots/json-output.png -->
![SmartFetch JSON output](docs/screenshots/json-output.png)

## Supported platforms

| Platform | Status | Information |
|---|---|---|
| Linux | Full | Detailed collectors, desktop/session, terminal, battery, DMI, network and optional package managers |
| Windows | Beta | OS/build, CPU, RAM, disk, display, GPU, shell and uptime; unsupported fields are shown as N/A |
| FreeBSD | Basic | OS, kernel, CPU/model, RAM, uptime, shell and package count through pkg |
| OpenBSD | Basic | OS, kernel, CPU/model, RAM where sysctl exposes it, uptime, shell and pkg_info count |
| macOS | Basic | OS, kernel, CPU, hardware model, RAM, uptime, shell and Homebrew count |

The depth of hardware information depends on what the operating system exposes and the permissions available to the current user.

## Requirements

- GCC or Clang with C11 support.
- GNU Make.
- libcurl development headers and library.
- MinGW-w64 and a MinGW-compatible libcurl package for the Windows target.

Install build requirements:

```sh
# Debian / Ubuntu
sudo apt install build-essential libcurl4-openssl-dev

# Fedora
sudo dnf install gcc make libcurl-devel

# Arch Linux
sudo pacman -S base-devel curl
```

## Build and install

```sh
git clone https://github.com/Yassine-Jemi01/SmartFetch.git
cd SmartFetch
make
./sfetch
sudo make install
```

The default install prefix is `/usr/local`. Override it with `make PREFIX=/usr`. The logos and example config are installed under `/usr/share/smartfetch`, and the manual page is installed as `sfetch(1)`.

When `setcap` is available, `make install` grants the installed binary `cap_dac_read_search` so it can read the DMI table for RAM-type detection without requiring root. This capability is optional; RAM type may otherwise be unavailable to an unprivileged user.

Uninstall the installed binary, manual page and shared SmartFetch data:

```sh
sudo make uninstall
```

## Distribution packages

### Arch Linux / AUR

A `PKGBUILD` is provided at `packaging/PKGBUILD`. Once the package has been published to the AUR, install it with:

```sh
yay -S smartfetch
# or
paru -S smartfetch
```

To build the recipe locally before AUR publication, copy `packaging/PKGBUILD` into an empty directory and run `makepkg -si`.

### Fedora / COPR

The RPM spec is at `packaging/smartfetch.spec`. Build an RPM locally with:

```sh
sudo dnf install rpm-build gcc make libcurl-devel
rpmbuild -ba packaging/smartfetch.spec
```

For COPR, create a COPR project and configure it to build this repository's source archive/spec, or submit the spec to an existing project. Install the resulting package using the repository name provided by its maintainer:

```sh
sudo dnf copr enable <owner>/<project>
sudo dnf install smartfetch
```

### Debian / Ubuntu (.deb)

Debian packaging metadata is kept under `packaging/debian/`. Copy it to the source root and build:

```sh
sudo apt install devscripts debhelper build-essential libcurl4-openssl-dev
cp -a packaging/debian ./debian
dpkg-buildpackage -us -uc -b
```

Install the generated package with `sudo apt install ./../smartfetch_1.1.0-1_*.deb`.

## Windows (MinGW)

The Makefile includes a Windows target, so a separate manual GCC command is not needed:

```sh
make windows
./sfetch.exe
```

Use a MinGW-w64 toolchain with libcurl headers and libraries available to the cross-compiler. The compiler defaults to `x86_64-w64-mingw32-gcc`; override it with `make windows MINGW_CC=<compiler>`. Optional custom curl link flags can be passed through `MINGW_CURL_LIBS`.

## Command-line options

| Option | Description |
|---|---|
| `-h`, `--help` | Show help |
| `--version` | Show semantic version and optional Git commit suffix |
| `-u`, `--update` | Check the upstream Git commit |
| `--no-color` | Disable ANSI colors |
| `--no-ascii` | Hide the distribution logo |
| `--logo <name>` | Force a logo by name |
| `--json` | Print all collected data as valid JSON, without art or color |
| `--config <path>` | Read a config file from a custom path |

Available logo names: `auto`, `arch`, `cachyos`, `endeavouros`, `debian`, `fedora`, `linuxmint`, `ubuntu`, `windows`, `opensuse`, `nixos`, `gentoo`, `manjaro`, `popos`, `kali`, `alpine`, `macos`, and `freebsd`.

Examples:

```sh
sfetch --version
sfetch --no-color
sfetch --no-ascii
sfetch --logo nixos
sfetch --json | jq .
sfetch --config ./my-smartfetch.conf
```

The update checker compares Git commit IDs. Builds made from downloaded source archives or release binaries have no embedded Git hash and print a clear message explaining that commit-level comparison is unavailable.

## Configuration

SmartFetch reads:

- `$XDG_CONFIG_HOME/smartfetch/config`, when `XDG_CONFIG_HOME` is set to an absolute path.
- Otherwise, `~/.config/smartfetch/config`.

Use `--config <path>` to override the location. Missing files are ignored; malformed files produce a warning and use defaults. Command-line options take precedence over configuration values.

Example:

```ini
# Display fields in this order.
show = os,kernel,cpu,ram,uptime,storage

# Logo: auto or one of the supported logo names.
logo = auto

colors = true
ascii = true
```

Supported keys:

| Key | Values | Meaning |
|---|---|---|
| `show` | Comma-separated field keys | Controls which rows are displayed and their order |
| `logo` | Supported logo name or `auto` | Selects the ASCII logo |
| `colors` | `true` / `false` | Enables or disables colors |
| `ascii` | `true` / `false` | Shows or hides the logo |

Field keys include `os`, `kernel`, `uptime`, `os_age`, `cpu`, `cpu_temp`, `ram`, `storage`, `display`, `gpu`, `shell`, `flatpak`, `de_wm`, `session`, `terminal`, `terminal_font`, `battery`, `host`, `model`, `network`, `interface`, `nix`, `snap`, `brew`, and `cargo`. Optional hardware fields are omitted when they are not present or detectable; battery is hidden when no battery exists.

A commented example is also provided as `config.example` and installed to `/usr/share/smartfetch/config.example`.

## Development and tests

Build with warnings enabled:

```sh
make clean
make CFLAGS="-O2 -std=c11 -Wall -Wextra -Werror"
```

Run the smoke tests (requires `jq`):

```sh
sh tests/smoke.sh
```

The GitHub Actions workflow builds with GCC and Clang, runs cppcheck and smoke tests, and builds the Windows executable with MinGW. A separate workflow attaches Linux and Windows binaries and a source-data bundle to GitHub releases created from version tags.

## Project layout

```text
C_code/                 Application, UI and focused collectors
H_code/                 Shared system and collector headers
Ascii_art/              Distribution logos
tests/                  Smoke tests
packaging/              AUR, RPM and Debian packaging metadata
.github/workflows/      CI and release workflows
Makefile
sfetch.1
config.example
```

## License

SmartFetch is distributed under the MIT License. See [LICENSE](LICENSE).
