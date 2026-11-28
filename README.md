<p>
  <img src="assets/ronux.png" width="72" align="right" alt="Ronux logo">
</p>

# Ronux

## Credits to [Zephkek](https://github.com/Zephkek/) for [Blox7](https://github.com/Zephkek/Blox7) which this project uses

Ronux runs the Android build of Roblox as a native Linux process. There is no emulator and no
virtual machine: Roblox's x86-64 `libroblox.so` runs directly on the host CPU, while Ronux
provides the Android libc, JNI runtime, graphics, input and audio interfaces it expects.

<p align="center">
  <img src="docs/bedwars.jpg" width="32%" alt="BedWars">
  <img src="docs/lobby.jpg" width="32%" alt="A murder mystery lobby">
  <img src="docs/shooter.jpg" width="32%" alt="yahu tactical shooter">
</p>

## What it does

- **Bionic compatibility layer.** Android libc calls are translated to host Linux syscalls by
  `src/compat/`; raw `syscall` instructions from Roblox are handled by the same layer.
- **JNI VM.** Roblox's Java code does not run. Native calls into Java are answered in C++ by
  the JNI VM in `src/jnivm/`.
- **ELF loader.** The vendored mcpelauncher linker in `third_party/mcpelauncher-linker/` loads
  `libroblox.so` and its Android dependencies into the host process.
- **Graphics and audio.** Android EGL, GLES and Vulkan calls go through SDL3, ANGLE and the
  host Vulkan loader. OpenSL ES and FMOD audio go through SDL audio.
- **Sign-in helper.** A separate GTK/WebKitGTK helper (`ronux_webview_helper`) handles the
  Roblox login page and keeps WebKit out of the process that runs Roblox.
- **Updater.** `ronux_updater` downloads and verifies compatible Roblox APK payloads.

## Requirements

A 64-bit Linux desktop with a Vulkan or OpenGL ES 3.0 driver and a Wayland or X11 session.
The build needs recent libraries (SDL3 3.4+, libadwaita 1.6+, WebKitGTK 6.0), so use a
current distribution such as Arch Linux, Debian trixie+ or Ubuntu 25.04+.

Build dependencies:

| Debian / Ubuntu | Arch Linux |
| --- | --- |
| `build-essential`, `cmake`, `ninja-build`, `pkg-config`, `git`, `python3` | `base-devel`, `cmake`, `ninja`, `pkgconf`, `git`, `python` |
| `libssl-dev`, `libcurl4-openssl-dev`, `nlohmann-json3-dev` | `openssl`, `curl`, `nlohmann-json` |
| `libyaml-dev`, `libminizip-dev`, `libcapstone-dev`, `libelf-dev` | `libyaml`, `minizip`, `capstone`, `elfutils` |
| `libgio-2.0-dev`, `libsecret-1-dev`, `libgtk-4-dev`, `libadwaita-1-dev`, `libwebkitgtk-6.0-dev` | `glib2`, `libsecret`, `gtk4`, `libadwaita`, `webkitgtk-6.0` |
| `libsdl3-dev`, `libsdl3-ttf-dev`, `libplacebo-dev`, `libpng-dev`, `libutf8proc-dev`, `libfontconfig1-dev` | `sdl3`, `sdl3_ttf`, `libplacebo`, `libpng`, `libutf8proc`, `fontconfig` |
| `lld`, `binutils` | `lld`, `binutils` |

Install them with, for example:

```bash
sudo apt install build-essential cmake ninja-build pkg-config git python3 \
  libssl-dev libcurl4-openssl-dev nlohmann-json3-dev libyaml-dev libminizip-dev \
  libcapstone-dev libelf-dev libgio-2.0-dev libsecret-1-dev libgtk-4-dev \
  libadwaita-1-dev libwebkitgtk-6.0-dev libsdl3-dev libsdl3-ttf-dev \
  libplacebo-dev libpng-dev libutf8proc-dev libfontconfig1-dev lld binutils
```

or on Arch Linux:

```bash
sudo pacman -S --needed base-devel cmake ninja pkgconf git python \
  openssl curl nlohmann-json libyaml minizip capstone elfutils glib2 libsecret \
  gtk4 libadwaita webkitgtk-6.0 sdl3 sdl3_ttf libplacebo libpng libutf8proc \
  fontconfig lld binutils
```

## Building

Vendored dependencies are included in `third_party/`, so no submodule setup is needed.
Tests are off by default in the command below; drop `-DBUILD_TESTING=OFF` to build them
(Google Test is fetched from GitHub during configure).

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=OFF
cmake --build build
```

This writes `build/ronux`, `build/ronux_updater`, `build/ronux_webview_helper`,
`build/ronux_failure_dialog`, `build/ronux_cookie_helper` and the `lib*.so` Android stubs
into `build/`.

If `ld.lld` or `elfedit` is unavailable, the Linuxulator socket helper can be skipped:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=OFF -DRONUX_BUILD_FREEBSD_SOCKET_HELPER=OFF
cmake --build build
```

To install into a prefix (optional):

```bash
cmake --install build --prefix "$HOME/.local"
```

Installing also adds desktop entries for Ronux and Ronux Studio, so both appear in the
applications menu and can be pinned to a desktop or dock.

## Running

Run the binary from the build directory so it finds the helper and stubs next to it:

```bash
./build/ronux
```

On first start Ronux downloads a compatible Roblox payload (roughly 150 MB) and opens the
GTK sign-in window. If you built elsewhere, point it at the helper explicitly:

```bash
RONUX_WEBVIEW_HELPER=/path/to/build/ronux_webview_helper ./build/ronux
```

Settings live in `~/.config/ronux/config.yaml`. Start from the documented example:

```bash
mkdir -p ~/.config/ronux
cp config/ronux.example.yaml ~/.config/ronux/config.yaml
```

The example covers the graphics backend, frame-rate limit, device profile, auth and
performance options. Logs are written under `~/.local/state/ronux/logs/`.

Useful environment variables:

- `RONUX_CONFIG_ROOT` — override the config directory.
- `RONUX_DATA_ROOT`, `RONUX_CACHE_ROOT`, `RONUX_STATE_ROOT` — override the XDG directories.
- `RONUX_GUEST=1` — skip the first-launch sign-in prompt.
- `RONUX_SKIP_FIRST_LAUNCH_LOGIN=1` — same, without guest mode.
- `RONUX_WEBVIEW_HELPER` — path to the sign-in helper.
- `RONUX_GRAPHICS_BACKEND=direct-vulkan|opengl|system|angle-vulkan`.

## Ronux Studio

`ronux-studio` is a separate launcher for Roblox Studio. It downloads Roblox's official
Windows Studio payload, verifies each package with its published MD5, and starts
`RobloxStudioBeta.exe` through a Wine or Proton installation that you provide. No Wine build
is bundled. The build writes `build/ronux-studio` alongside the main Ronux binary.

```bash
# Graphical launcher
./build/ronux-studio

# Check for a new Studio version, install it, or start it directly
./build/ronux-studio --check
./build/ronux-studio --install
./build/ronux-studio --open

# Start with a place or roblox-studio: link
./build/ronux-studio --open "roblox-studio:game?placeId=12345"
```

On first launch Ronux Studio creates `~/.config/ronux-studio/config.yaml` and
`~/.local/share/ronux-studio/` (versions, downloads, mods and a private `wineprefix`). Start
from the documented example:

```bash
mkdir -p ~/.config/ronux-studio
cp config/ronux-studio.example.yaml ~/.config/ronux-studio/config.yaml
```

Use the Settings dialog or the config file to choose the Wine binary, prefix and renderer.
Ronux Studio looks at `wine.binary`, then `RONUX_STUDIO_WINE`, `WINE`, `wine64`, `wine` and
installed Steam Proton versions. `RONUX_STUDIO_WINEPREFIX` and `WINEPREFIX` can override
the prefix when `wine.prefix` is `auto`.

Studio versions are installed side by side. If a newly installed version stops within 20
seconds, Ronux Studio marks it as refused and returns to the last version that stayed
running. Settings include automatic updates, `roblox-studio:` link registration through
`gio mime`, and cursor/font/icon replacements from the Mods folder.

Useful environment variables:

- `RONUX_CONFIG_ROOT` — override the config directory.
- `RONUX_DATA_ROOT`, `RONUX_CACHE_ROOT`, `RONUX_STATE_ROOT` — override the XDG directories.
- `RONUX_STUDIO_WINE` — Wine/Proton binary to use.
- `RONUX_STUDIO_WINEPREFIX` — Wine prefix to use.

Ronux Studio's `ronux-studio.desktop` can also be used as the default `roblox-studio:` and
`roblox-studio-auth:` handler after enabling link registration in Settings.

## License

Copyright 2026 Zeph. Apache 2.0, see [LICENSE](LICENSE) and [NOTICE](NOTICE). Bundled
third-party code keeps its own license. Ronux's Android runtime is based on
[Mocktail](https://github.com/komaruworld/mocktail).

Ronux is not affiliated with Roblox Corporation.
