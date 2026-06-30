# Cloud Commander — Build & Package Guide

> Renamed from "Rclone Commander" → **Cloud Commander**.
> Binary: `CloudCommander`. CMake project: `CloudCommander`. Package: `cloud-commander`.

## Quick start (local build)

```bash
tar xf cloudcommander-1.0.0-src.tar.gz
cd cloudcommander-1.0.0

# Ubuntu / Debian
sudo apt install build-essential cmake ninja-build \
  qt6-base-dev qt6-base-dev-tools rclone

# Fedora / RHEL
sudo dnf install cmake ninja-build gcc-c++ qt6-qtbase-devel rclone

# Arch
sudo pacman -S cmake ninja qt6-base extra-cmake-modules rclone

mkdir build && cd build
cmake .. -G Ninja -DCMAKE_BUILD_TYPE=Release
ninja
sudo ninja install        # → /usr/local/bin/CloudCommander
```

---

## What's new in this pass

| Change | Detail |
|---|---|
| **Renamed** | App, binary, QSettings org/app name, CMake project, .desktop, man page, AppStream ID, PKGBUILD, AppImage recipe, CI workflows — all `Rclone Commander` → `Cloud Commander` |
| **New icon** | Custom SVG: dark blue rounded-square badge, fluffy cloud in the background, three file icons (folder, document, spreadsheet) layered in front, small sync arrow underneath. Rasterized to 16–256px PNGs for the hicolor icon theme. |
| **Icon integration** | Embedded via `resources/resources.qrc` → compiled into the binary itself (`:/icons/cloud-commander.svg`), so the window icon and About-box icon work even without the system icon theme installed. Also installed system-wide to `/usr/share/icons/hicolor/*/apps/` for the .desktop launcher. |
| **New-tab picker** | The "+" button next to the tab strip now opens a `NewTabDialog` — a proper location picker (Places / Devices / Cloud Accounts / Recent, plus manual path entry with Browse…) instead of just duplicating the current tab's path. Selections are persisted to a "Recent" list via `QSettings`. |

---

## Icon design

`resources/cloud-commander.svg` — 256×256, layered:
1. Dark blue gradient rounded-square background with subtle stars
2. Large soft background cloud (depth)
3. Foreground fluffy cloud (gradient-filled, drop-shadowed)
4. Three file icons sitting in front of the cloud: a yellow folder, a white document with text lines, a green spreadsheet-style document with a grid
5. A small upward sync arrow beneath, hinting at cloud upload/sync
6. A subtle blue border ring

---

## Package formats

| Format    | Command                        | Output file                            |
|-----------|--------------------------------|----------------------------------------|
| `.deb`    | `cpack -G DEB`                 | `cloud-commander-1.0.0-Linux.deb`     |
| `.rpm`    | `cpack -G RPM`                 | `cloud-commander-1.0.0-Linux.rpm`     |
| `.AppImage` | `packaging/appimage/build-appimage.sh` | `CloudCommander-1.0.0-x86_64.AppImage` |
| Arch `.pkg.tar.zst` | see `packaging/arch/PKGBUILD` | built via `makepkg -si` |

---

## GitHub Actions CI/CD

### `.github/workflows/build.yml` — Release pipeline
Triggered on **version tags** (`v*.*.*`) and pushes to `main`.

| Job             | Runner            | Produces                       |
|-----------------|-------------------|---------------------------------|
| `build-deb`     | ubuntu-22.04      | `.deb` (libqt6, rclone depends) |
| `build-rpm`     | fedora:40 container | `.rpm`                        |
| `build-arch`    | archlinux container | `.pkg.tar.zst`                |
| `build-appimage`| ubuntu-22.04      | `.AppImage` (self-contained)    |
| `release`       | ubuntu-22.04      | GitHub Release with all assets  |

### `.github/workflows/ci.yml` — PR checks
- Fast compile check (Debug + `-Werror`)
- `clang-format` diff check against `.clang-format` spec
- `cmake-lint` report

### Creating a release

```bash
git tag v1.0.0
git push origin v1.0.0
```

All four packages build in parallel, then get uploaded to the GitHub Release automatically.

---

## Packaging directory layout

```
packaging/
├── cloud-commander.desktop.in        Desktop entry (configured by CMake)
├── cloud-commander.1                 Man page
├── io.github.cloudcommander.metainfo.xml  AppStream metadata
├── rpm-post-install.sh               RPM %post scriptlet
├── rpm-post-uninstall.sh             RPM %postun scriptlet
├── icons/
│   ├── scalable/cloud-commander.svg
│   ├── 16x16/  22x22/  32x32/  48x48/
│   ├── 64x64/  128x128/  256x256/
│   └── (each contains cloud-commander.png)
├── appimage/
│   ├── AppRun                        AppImage entrypoint wrapper
│   ├── AppImageBuilder.yml           appimage-builder v1 recipe
│   └── build-appimage.sh             linuxdeploy-based build script
└── arch/
    ├── PKGBUILD                      Arch Linux / AUR build recipe
    └── .SRCINFO                      AUR metadata

resources/
├── cloud-commander.svg               Same icon, embedded into the binary
├── cloud-commander.png               256px fallback raster
└── resources.qrc                     Qt resource manifest (:/icons/...)
```
