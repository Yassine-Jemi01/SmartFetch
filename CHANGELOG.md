# Changelog

All notable SmartFetch changes are documented here.

## [1.1.0] - 2026-12-10

### Added
- Fixed semantic version independent of the optional Git commit suffix.
- `--version`, `--no-color`, `--no-ascii`, `--logo`, `--json` and `--config` flags.
- JSON serialization for collected system information.
- XDG-aware configuration file with display order, logo, color and ASCII settings.
- Dynamic info-line storage instead of a fixed line-count constant.
- Additional Linux details for desktop/session, terminal/font, battery, DMI model and network interface/address.
- Optional package counters for Nix, Snap, Homebrew and Cargo.
- Basic FreeBSD, OpenBSD and macOS collectors.
- Additional ASCII logos for openSUSE, NixOS, Gentoo, Manjaro, Pop!_OS, Kali, Alpine, macOS and FreeBSD.
- `make uninstall`, MinGW Windows target and installed `sfetch(1)` manual page.
- GitHub Actions CI/release workflows, smoke tests and AUR/RPM/DEB packaging metadata.

### Changed
- Split the Linux system collector into focused source files.
- Reworked version display and update checks to handle downloaded source archives without Git metadata.
- Updated command help, documentation and package installation instructions.

### Preserved
- Existing Windows system collectors and MinGW build support.
- Existing CPU, temperature, RAM/DMI, disk, display, GPU, shell, Flatpak and uptime data on Linux.
- Existing terminal appearance and default core field order.
