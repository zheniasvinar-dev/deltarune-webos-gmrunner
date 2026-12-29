# Deltarune (via `gmrunner`) on LG webOS 3.9 TV — Port & Research Notes

> **No copyrighted game files are included.** You must supply your own `data.win` and game assets.
>
> **Bottom-line verdict:** Even though `gmrunner`, PulseAudio audio, saves, UDP keyboard, and **FFmpeg 7.1.1 video cutscenes** all work, the LG `43UJ635V` (`860 MiB` RAM) **cannot keep up with heavier chapters (Ch3/Ch5)** — in practice, gameplay and heavy scenes still turn into a **slideshow / stutter** and trigger **watchdog reboots** despite a 1 GB USB swapfile and texture budget tuning. Only Chapter 1 is light enough to run comfortably.

Experimental native port of [KliffDesaix/gmrunner](https://github.com/KliffDesaix/gmrunner) (open-source C++ GameMaker `data.win` runner) cross-compiled for **LG webOS 3.9** Smart TVs (`armv7l`, soft-float ABI, `glibc 2.19`, `SDL 2.0.4`, OpenGL ES 2).

Also includes a standalone static `armv7l` musl build of `fastfetch` (`v2.40.4`).

---

## Tested Hardware

| Component | Spec |
|---|---|
| **TV Model** | LG `43UJ635V` (webOS TV Lite) |
| **OS / Firmware** | `Rockhopper release 3.9.3-62917 (dreadlocks2-dudhwa)` / `06.10.75` |
| **Kernel** | `Linux 4.4.3-208.drd4tv.3 armv7l` |
| **SoC / CPU** | Realtek `rtd289x` (4 cores @ 1.15 GHz, ARMv7, VFPv3, NEON) |
| **GPU** | `PowerVR Rogue GE7800` (OpenGL ES 3.2 driver / GLES 2 path) |
| **RAM / Swap** | `860 MiB` RAM (only ~`200–240 MiB` free for apps) + `600 MiB` default swap |
| **glibc / ABI** | `glibc 2.19`, `ld-linux.so.3`, **soft-float ABI** (`Version5 EABI, soft-float ABI`) |
| **SDL2** | LG custom `libSDL2-2.0.so.0.4.0` (Wayland + PulseAudio + broken `webosaudio`) |
| **Storage** | `/mnt/lg/appstore` (`635 MB`, ~`260 MB` free), `/mnt/lg/cmn_data` (`488 MB`, ~`285 MB` free) |

---

## What Worked

- **`fastfetch` (`v2.40.4`)**: Built statically with `armv7l-linux-musleabihf-gcc` (1.5 MB stripped `static-pie`). Runs cleanly from `/home/root/.local/bin/fastfetch`.
- **`gmrunner` cross-compilation**: Built cleanly with [openlgtv/buildroot-nc4](https://github.com/openlgtv/buildroot-nc4) (`arm-webos-linux-gnueabi`, GCC 16.2.0, `-static-libstdc++ -static-libgcc`, `-DGMR_TARGET=handheld`). Final stripped binary is **4.2 MB**.
- **Native webOS `.ipk` packaging**: `launcher/build_ipk.py` creates a clean `ar` archive compatible with webOS 3.x `com.webos.appInstallService/dev/install` and `sam` launcher.
- **Deltarune Chapter 1**:
  - `data.win` (12.5 MB, 9 texture pages, 0 shaders) + 51 referenced `mus/*.ogg` files (~70 MB total).
  - Runs at **1920×1080 fullscreen** (`PowerVR Rogue GE7800`, OpenGL ES 2), **~1.5–3.7 ms/frame**.
  - Load time: **1.37–1.99 s**.
- **Audio (FIXED)**: Bypassed LG's broken `webosaudio` driver by routing SDL2 straight to the TV's PulseAudio ALSA sink:
  ```sh
  export SDL_AUDIODRIVER=pulseaudio
  export PULSE_SERVER=unix:/var/run/pulse/native
  export PULSE_SINK=pcm_output
  ```
- **Persistent saves (FIXED)**: Passed `--save-dir "$DIR/saves"` and `XDG_DATA_HOME="$DIR/saves"` inside the app sandbox (`ext4`, `chmod 777`). Verified writing `true_config.ini`, `dr.ini`, `filech5_0`, `filech5_9`.
- **Deltarune Chapter 3 (Partial, FFmpeg video verified)**:
  - `data.win` (120.4 MB, 33 texture pages, **21/21 shaders compiled**) + 106 referenced `mus/*.ogg` files (~222 MB tar).
  - **Video playback (FIXED)**: Cross-compiled minimal static **FFmpeg 7.1.1** (`mov`/`matroska`/`ogg`, `h264`/`vp8`/`vp9`, `aac`/`mp3`/`vorbis`/`opus`) and linked it into `bin/gmrunner-ffmpeg` (7.9 MB).
  - Verified playing `vid/tennaIntroF1_compressed_28.mp4` (`640x480, 40.9 s, with sound`) in `room_dw_couch_video`.
  - Still suffers from slideshow/stutter and occasional TV freezes/reboots under real-time gameplay on 860 MiB RAM.
- **Deltarune Chapter 5 (Partial)**:
  - `data.win` (157.8 MB, 252 rooms, 1735 objects, 7326 scripts, 8538 sprites, 765 sounds, **66/66 shaders compiled**).
  - Stored on a 30 GB USB flash drive formatted as `ext4` and bind-mounted into the app jail.
  - Boots to `room_intro_ch5` → `PLACE_MENU` (~`2.2–4 ms/frame`) and runs into Dark World (`room_dw_garden_intro`, `room_dw_pink_encounter`).
- **Remote Keyboard from PC (FIXED)**:
  - Built a direct **UDP `:5555` key injector** into `gmrunner` (`patches/gmrunner-webos.patch`) paired with `src/kbd_udp.c` on a Linux PC (`EVIOCGRAB` on a second USB keyboard). <1 ms latency, bypasses Wayland and `uinput` completely.

---

## Bugs, Limitations & Workarounds Encountered

1. **`SDL_Init failed: registerScreenSaverRequest(1) failed`**
   - *Cause:* LG's `libSDL2-2.0.so.0.4.0` calls `HLunaServiceCall("luna://com.webos.service.tvpower/power/registerScreenSaverRequest", ...)` inside `SDL_Init` and aborts if it fails.
   - *Fix:* `src/shim.c` (`libwebos_shim.so` via `LD_PRELOAD`) hooks `dlsym` using `dlvsym(RTLD_NEXT, "dlsym", "GLIBC_2.4")` and stubs `registerScreenSaverRequest` to return `0`.
   - *Note:* Do **not** use `__libc_dlsym` on glibc 2.19 — it segfaults inside SDL's Wayland symbol loader.

2. **Black screen / `SDL_GL_SwapWindow` (`eglSwapBuffers`) hangs at frame ~20–25**
   - *Cause:* Launching directly from SSH (`root`) without registering through webOS `sam` causes the Wayland compositor (`surface-manager`) to stop releasing swap buffers.
   - *Fix:* Package as a native webOS `.ipk` (`org.webosbrew.deltarune`), move game files into the app sandbox (`/media/developer/apps/usr/palm/applications/<id>/game`), set `WEBOS_GL_DISABLE_THREADED_RENDERING=1`, and launch via `luna-send -n 1 luna://com.webos.applicationManager/launch`.

3. **`libbz2.so.1: cannot open shared object file`**
   - *Cause:* TV ships `/usr/lib/libbz2.so.0` instead of `libbz2.so.1`.
   - *Fix:* `ln -sf /usr/lib/libbz2.so.0 "$DIR/libbz2.so.1"` with `LD_LIBRARY_PATH` including `$DIR`.

4. **`[audio] [ERROR] Failed to Create RM Handle.`**
   - *Cause:* LG's default `webosaudio` SDL2 backend requires a TV resource manager handle.
   - *Fix:* Use `SDL_AUDIODRIVER=pulseaudio`, `PULSE_SERVER=unix:/var/run/pulse/native`, `PULSE_SINK=pcm_output` (avoid `pndk`, which is a `module-null-sink.c`).

5. **USB flash drive formatted as `exFAT` not mounted**
   - *Cause:* webOS 3.9 kernel `4.4.3` supports `ext2/3/4`, `vfat`/`tfat`, and `ntfs`/`tntfs` — no `exfat`/`texfat` driver.
   - *Fix:* Formatted `/dev/sda1` as `ext4` (`mkfs.ext4 -F -L DELTARUNE`) and bind-mounted into `/var/palm/jail/<app_id>/media/developer/apps/usr/palm/applications/<app_id>/game`. (Note: mounts do not persist after reboot unless re-mounted via init script.)

6. **`.ipk` install fails with `Failed to extract package` (`errorCode: -5`)**
   - *Cause:* GNU `ar` symbol table/trailing slashes in archives created on desktop Linux can be rejected by webOS 3.x extractor.
   - *Fix:* `launcher/build_ipk.py` writes a minimal clean `ar` header directly in Python.

7. **Bluetooth gamepad on webOS 3.9**
   - *Cause:* No BlueZ / `bluetoothctl`; TV uses proprietary MediaTek `mtkbt` + `btmngr` (`com.webos.service.bluetooth`) aimed at LG Magic Remote and BT audio.

8. **Virtual `uinput` keyboard (`src/uinput_kbd.c`) ignored by `gmrunner`**
   - *Cause:* webOS Wayland compositor did not deliver hot-plugged `uinput` keyboard events to the running SDL2 app.
   - *Fix:* Added non-blocking UDP `:5555` key receiver directly into `gmrunner` (`patches/gmrunner-webos.patch`) + PC forwarder `src/kbd_udp.c`.

9. **Video cutscenes (`room_dw_garden_video` / `room_dw_couch_video`) originally showed black screen**
   - *Cause:* Initial `gmrunner` build had FFmpeg disabled.
   - *Fix:* Built minimal static **FFmpeg 7.1.1** (`--disable-asm --enable-neon --disable-everything ...`) for `arm-webos-linux-gnueabi` and linked into `bin/gmrunner-ffmpeg`.
   - *FFmpeg 7.1.1 quirk:* Linking `h264` without `hevc`/`av1` failed with `undefined reference to ff_aom_uninit_film_grain_params` — solved with a 1-line stub in `src/runtime/Video.cpp` (included in `patches/gmrunner-webos.patch`).
   - *Note:* `swscaler` prints `No accelerated colorspace conversion found from yuv420p to rgba` (software conversion adds CPU overhead on Cortex-A9/rtd289x).

10. **Chapter 5 RAM limit / slideshow / watchdog reboots on 860 MiB TV**
    - *Cause:* Chapter 5 (`158 MB` `data.win`, 75 texture pages, 66 shaders) exceeds the TV's physical free RAM (`~200–240 MiB` free for apps).
      - At `GMR_TEXTURE_BUDGET_MB=48`, texture eviction caused **424 ms frame spikes** (slideshow) in `room_dw_pink_encounter` due to USB 2.0 read speed (`~6.8 MB/s`).
      - At `GMR_TEXTURE_BUDGET_MB=128`, RAM pressure triggered **TV watchdog reboots**, even with a **1 GB `ext4` swapfile** on USB.
    - *Takeaway:* **Chapter 1** runs smoothly on 860 MiB webOS TVs; **Chapter 5** needs more physical RAM than this TV provides.

---

## Repository Structure

```text
bin/
  gmrunner               # ARMv7 softfp webOS binary (no FFmpeg, 4.2 MB)
  gmrunner-ffmpeg        # ARMv7 softfp webOS binary (+ static FFmpeg 7.1.1, 7.9 MB)
  libwebos_shim.so       # LD_PRELOAD shim for registerScreenSaverRequest
  kbd_udp                # x86_64 Linux PC evdev -> UDP :5555 forwarder
  uinput_kbd             # ARMv7 TV uinput virtual keyboard (earlier experiment)
  fastfetch-armv7l-musl  # Static ARMv7 musl fastfetch v2.40.4
src/
  shim.c                 # Source for libwebos_shim.so
  kbd_udp.c              # Source for PC evdev -> UDP keyboard forwarder
  kbd_forward.c          # Source for earlier SSH-piped evdev forwarder
  uinput_kbd.c           # Source for earlier TV uinput receiver
patches/
  gmrunner-webos.patch   # Diff against KliffDesaix/gmrunner (SDL hints + UDP :5555)
launcher/
  appinfo.json           # webOS native app manifest
  run.sh                 # Launcher script (PulseAudio, saves, texture budget)
  build_ipk.py           # Minimal webOS 3.x .ipk builder
```

## Build Notes

```bash
# 1. Cross-compile gmrunner with openlgtv/buildroot-nc4
git clone --depth 1 https://github.com/KliffDesaix/gmrunner.git
git -C gmrunner apply /path/to/patches/gmrunner-webos.patch
cmake -S gmrunner -B gmrunner-build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=/path/to/arm-webos-linux-gnueabi_sdk-buildroot/share/buildroot/toolchainfile.cmake \
  -DCMAKE_BUILD_TYPE=Release \
  -DGMR_TARGET=handheld
cmake --build gmrunner-build --target gmrunner -j$(nproc)

# 2. Build webOS shim
arm-webos-linux-gnueabi-gcc -shared -fPIC -O2 -o libwebos_shim.so src/shim.c -ldl

# 3. Build PC UDP keyboard forwarder
gcc -O2 -o kbd_udp src/kbd_udp.c
./kbd_udp /dev/input/by-id/<your-second-keyboard>-event-kbd <TV_IP> 5555
```

## Credits
- [KliffDesaix/gmrunner](https://github.com/KliffDesaix/gmrunner) — open-source GameMaker runner
- [openlgtv/buildroot-nc4](https://github.com/openlgtv/buildroot-nc4) — LG webOS native buildroot SDK
- [fastfetch-cli/fastfetch](https://github.com/fastfetch-cli/fastfetch) — system info tool
