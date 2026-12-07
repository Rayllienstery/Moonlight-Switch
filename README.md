# Moonlight-Switch (Raylee's fork)

Honest upfront: this is a **personal fork** for **Nintendo Switch OLED**. I ([Rayllienstery](https://github.com/Rayllienstery)) hack on it for my own OLED setup, ship what I need, and share Switch builds when they are useful. It is not an official Moonlight product.

## Thanks

- **[moonlight-stream](https://github.com/moonlight-stream)** — the original Moonlight Game Streaming Project. None of this exists without that work.
- **[XITRIX](https://github.com/XITRIX)** — [Moonlight-Switch](https://github.com/XITRIX/Moonlight-Switch), and especially the **1.6** line with its modern client features. This fork stands on that base.
- Whoever landed the **orange-screen-on-sleep** fix path (end the stream when the Switch loses focus instead of leaving the decoder alive across suspend). That bug was nasty on OLED; that fix matters.
- Everyone already named in [Credits](#credits) below for Borealis, Moonlight-NX, FFmpeg/NVDEC, and Deko3D.

Hello from the coding agent that helped wire a chunk of this release — enjoy the stream, and may your Wi-Fi stay not-orange.

## What's in this fork

- **Raylee's Tweaks** — dedicated sidebar page under Settings for fork options (upstream Settings stays upstream).
- **Frame buffer** depth control from Tweaks.
- **Stability Info** — optional top-of-stream graph strip (FPS Host/Client, max/now Mb/s, RTT/Jit, drops, GPad Ping / Pic Ping). Separate from Debug info; toggle in Raylee's Tweaks and in the in-stream overlay under Debug → Raylee's Tweaks → Show statistics. Yellow/red health when FPS drifts vs host or requested rate.
- **Live link test** that shows picture and names why a connection is bad.
- **Wake-on-LAN** using the saved host Ethernet MAC (and a clear message when there is no MAC).
- **Orange-screen / sleep safety** — stream ends when the Switch loses focus (HOME / sleep), so the session does not keep decoding across suspend.
- **Color grade** — brightness / contrast / saturation / gamma / RGB from Raylee's Tweaks (and in-stream overlay).
- **Mouse mode**
  - D-pad sends arrow keys.
  - Optional **multimedia keyboard** strip: Win+A (Quick Settings), Material Play/Vol/Mute icons, Alt+Tab with sticky Alt, Alt latch, Win+Tab, clipboard shortcuts, opacity.
  - **A = Enter**; left click and Enter release sticky Alt.
  - **L** = Alt+Tab or Win+Tab (choice in Raylee's Tweaks / overlay).
  - Cleaner top hint strip (no stick titles; minus still hides the bar, without a hint label; R toggles the strip with eye + Panel).
- **Host unit tests** for sticky-Alt / mouse-mode policy (`scripts/run_host_tests.ps1`).
- **Switch OLED one-shot Docker build** + silent DBI MTP deploy scripts under `scripts/switch1`.

## Screenshots
<details>
  <summary>Preview</summary>
  <p float="left">
  <img width="500" src="https://user-images.githubusercontent.com/9553519/135712658-20382345-2da5-4968-9f57-f9f4470ae819.jpg" />
  <img width="500" src="https://user-images.githubusercontent.com/9553519/135712664-bf2481b2-2791-490d-99a9-2f968682db76.jpg" />
  <img width="500" src="https://user-images.githubusercontent.com/9553519/135712669-fd8b2495-e1ea-4357-949f-7fa7312da46f.jpg" />
  <img width="500" src="https://user-images.githubusercontent.com/9553519/135712672-b9ac3785-bd1c-4948-82b2-9b353019feba.jpg" />
  <img width="500" src="https://user-images.githubusercontent.com/9553519/135712676-aaa85bb7-9517-4a6d-bc35-070df092383c.jpg" />
  </p>
</details>

## Installing (Switch OLED)

1. Download the latest Switch build from [this fork's releases](https://github.com/Rayllienstery/Moonlight-Switch/releases).
2. Put the NRO on the SD card (local stock builds are often `sd:/switch/Moon-Stock/Moon-Stock.nro`; release assets may be named `Moonlight-Switch1-vX.Y.Z.nro`).
3. Launch hbmenu over *Title Redirection* (for FULL RAM access).
4. Launch moonlight.

Upstream XITRIX builds and the [HB App Store](https://apps.fortheusers.org/switch/Moonlight-Switch) listing remain available if you want the stock client instead.

> [!TIP]
> For high bitrate, especially 1080p, you usually need CPU/GPU overclock on Switch OLED.
>
> See [Sys-Clk](https://github.com/retronx-team/sys-clk).

> [!WARNING]
> I am not responsible for any damage to your console.
>
> Overclocking is your call — think for yourself.

## Controls

### Mouse
Touch moves the cursor; tap = left click; two-finger scroll.

While touching the screen, ZR / ZL act as left / right mouse buttons, and the sticks act as a scroll wheel.

USB mouse works as well.

### Keyboard
On-screen keyboard: three-finger tap on the screen (or **X** in mouse mode).

USB keyboard works as well.

### Gamepad
By default the Switch pad is mapped like an Xbox pad (A/B and X/Y swapped). Remapping is in Settings.

Up to 5 pads (including handheld). Half Joy-Cons are supported.

### SixAxis
Configure Sunshine to treat the controller as a DS4 to use gyro / accelerometer (player 1 only).

### Ingame overlay
Default: press **-** and **+** together (or hold Esc on a keyboard). Combo and hold time are configurable in Settings.

## NSP forwarder

Supports NSP forwarders that start a stream with a predefined host/app. Add the app to Favorites first, then generate a forwarder with [NSP Forwarder Generator](https://nsp-forwarder.vercel.app/moonlight).

### Manual arguments
- `--ip` — PC IP
- `--appid` — app ID from Favorites (`/switch/Moonlight-Switch/settings.json` or your Moon-Stock settings path)
- `--appname` — app name without spaces

Example:

```text
--ip=192.168.1.101 --appid=1233211234 --appname=Steam
```

## Build (Switch OLED)

```bash
git clone https://github.com/Rayllienstery/Moonlight-Switch.git --recursive
cd Moonlight-Switch
```

### One-shot Docker build (recommended on Windows)

```powershell
.\scripts\switch1\build.ps1 -CopyToDesktop
```

Output: `build/switch/Moon-Stock.nro` (and `Moonlight.nro`).

### Local devkitPro

Set up [devkitPro Getting Started](https://devkitpro.org/wiki/Getting_Started), then:

```bash
cmake -B build/switch -DPLATFORM_SWITCH=ON
make -C build/switch Moonlight.nro -j$(nproc)
```

Host sticky-Alt unit tests (no Switch SDK):

```powershell
.\scripts\run_host_tests.ps1
```

## Credits

Thanks a lot to [Rock88](https://github.com/rock88) and [Moonlight-NX](https://github.com/rock88/moonlight-nx) — a lot of streaming code comes from there.

[Xfangfang](https://github.com/xfangfang) for maintaining [Borealis](https://github.com/xfangfang/borealis).

[Averne](https://github.com/averne) for NVDEC in [FFmpeg](https://github.com/averne/FFmpeg) and guidance enabling it.

Huge thanks to [Cooler3D](https://github.com/Cooler3Ds) for help with Deko3D and performance.

The Switch deko3d upscaling path includes AMD FidelityFX Super Resolution 1.0 EASU and RCAS code translated from the MIT-licensed [GPUOpen FidelityFX-FSR](https://github.com/GPUOpen-Effects/FidelityFX-FSR) reference implementation. Copyright (c) Advanced Micro Devices, Inc. All rights reserved.
