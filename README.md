<p align="center">
  <img src="gui/chiaking.png" width="160" alt="Rift Play icon">
</p>

<h1 align="center">Rift Play</h1>

<p align="center">
  <b>PlayStation Remote Play, tuned for the Retroid Pocket 6 on ArmadaOS.</b><br>
  Turn your RP6 into a dedicated remote play handheld for your PS5 / PS4.
</p>

<p align="center">
  <a href="../../releases/latest"><img alt="Download" src="https://img.shields.io/github/v/release/Boboetto/rift-play?label=download&style=for-the-badge"></a>
  <img alt="Platform" src="https://img.shields.io/badge/ArmadaOS-aarch64-8a6cff?style=for-the-badge">
  <img alt="License" src="https://img.shields.io/badge/license-AGPL--3.0-blue?style=for-the-badge">
</p>

<p align="center"><img src="docs/riftplay-home.png" width="820" alt="Rift Play home screen"></p>

> **Status: early / experimental.** The first builds are being tested on real hardware right now.
> Feedback and logs are very welcome in [Issues](../../issues).

---

## Why Rift Play

The Retroid Pocket 6 has a Snapdragon 8 Gen 2, a 1080p 120 Hz AMOLED screen and Wi‑Fi 7 —
more than enough to be a better remote play handheld than a dedicated one.
[ArmadaOS](https://armadaos.dev) gives it a real Linux system with Steam Game Mode.
Rift Play is a remote play client built specifically for that combination.

### What's different from stock chiaki-ng

| | chiaki-ng (Flathub) | Rift Play |
|---|---|---|
| Hardware video decoding on Snapdragon | ❌ not built in (VA-API / Vulkan only) | ✅ V4L2 mem2mem (Qualcomm video engine) |
| Software decoding | 1 thread | multithreaded (slice threads, no extra latency) |
| Decode latency | default | low-delay mode, no frame reordering buffer |
| CPU tuning | generic ARMv8 | tuned for Snapdragon 8 Gen 2 (Cortex‑X3/A715) |
| PS button on handhelds | — | ✅ Select+Start combo · edge-swipe touch bar |
| Home screen | list view | ✅ console-style launcher |
| 120 Hz panels | FIFO or tearing | ✅ low-latency Mailbox presentation, no tearing |
| OLED | — | ✅ true black theme · burn-in protection |
| HDR in Game Mode on ARM | — | 🧪 experimental: gamescope layer included, 10-bit CPU decoding |
| XR glasses | — | ✅ floating virtual screen · built-in VITURE head tracking (anchored / smooth follow) |
| DualSense in Steam Game Mode | Steam's virtual pad only (no triggers, HD haptics, gyro, touchpad) | ✅ the real DualSense, every feature |
| DualSense HD haptics over Bluetooth | rumble emulation | ✅ real voice-coil haptics |
| Settings | tab bar, dozens of options | ✅ 5 sections, quality presets for home and away, A/B controller navigation |
| Installs alongside the Flathub version | — | ✅ separate app ID |

### Roadmap

- [x] Hardware decoding path for Snapdragon (V4L2)
- [x] Multithreaded, low-latency software fallback
- [ ] Verified on RP6 + ArmadaOS (in progress)
- [x] High quality upscaling: 720p stream → 1080p screen, 1080p → 4K over USB‑C/TV out
- [x] New console-style home screen designed around the RP6 controls
- [x] PS button: Select+Start combo and edge-swipe touch quick bar (top or bottom, with Menu and Exit)
- [x] 3D side-by-side for XR glasses (stereo depth for the virtual screen)
- [x] DualSense: adaptive triggers, HD haptics over Bluetooth, gyro, touchpad and lightbar, in Game Mode too
- [ ] HDR verified on the RP6 (experimental switch in Settings → Streaming)
- [ ] AI 2D-to-3D depth conversion (research)
- [x] 120 Hz presentation tuning for the RP6 panel
- [x] OLED true black and burn-in protection
- [x] XR glasses mode with head tracking (VITURE, XREAL, Rokid, RayNeo)
- [ ] Zero-copy decoder → GPU path

### XR glasses

Plug VITURE, XREAL, Rokid or RayNeo glasses into the USB-C port. With **XR Mode = Auto**, VITURE and XREAL glasses are recognized as soon as they're plugged in, in Game Mode too.
Black is see-through on these glasses, so the game floats in front of you as a virtual screen. You can adjust its size and height.

**VITURE head tracking is built in.** Rift Play reads the glasses' motion sensor directly over USB, so there's no driver or plugin to install. Full 3DoF: the screen stays fixed in space all the way around you (360°), stays level when you tilt your head, and follows the glasses' optics. Choose **Anchored** or **Smooth Follow**, and use **Recenter** in the quick bar (swipe in from the top or bottom edge).
The first time, Linux needs a udev rule so apps can read the sensor. *Settings → Display & XR* shows the one-line command, with a Copy button.
Other brands can use [XRLinuxDriver](https://github.com/wheaney/XRLinuxDriver): Rift Play reads the head pose it publishes.

### Playing away from home (phone hotspot)

1. Sign in with PSN in *Settings → Remote Play*. Your console then shows up as "Available via PSN".
2. On the PS5, open *Settings → System → Power Saving → Features Available in Rest Mode* and turn on **Stay Connected to the Internet** and **Enable Turning On PS5 from Network**. Rift Play can then wake the console from rest mode while you're away.
3. *Settings → Streaming → Away from home*: **Maximum Performance** (720p, 8 Mbps, about 3.6 GB per hour) gives the lowest latency on mobile data.

More than one PSN account on the PS5: create one profile per account in *Settings → Accounts* and register the console from each. If a PS5 user has a login passcode, Rift Play asks for it (or remembers it as the console PIN).

### DualSense

Connect the DualSense over Bluetooth or USB. It works the same in Desktop Mode and in Game Mode, with nothing to configure:
- **Adaptive triggers**: every effect the game sends (multi-level resistance, weapon triggers, vibrating triggers) is passed through unchanged.
- **HD haptics, over Bluetooth too**: the PS5's voice-coil haptics, not rumble emulation. That frees the USB-C port for XR glasses.
- **Lightbar driven by the game** (police lights, health and so on), plus gyro, touchpad and player LEDs.
- In Game Mode Steam Input normally hides the controller behind a virtual pad with none of these features. Rift Play uses the real DualSense directly.

Bluetooth haptics are based on the reverse engineering in [SAxense](https://apps.sdore.me/SAxense) by egormanga (MPL-2.0).

The VITURE protocol code is based on the MIT-licensed reverse engineering in [mgschwan/viture_virtual_display](https://github.com/mgschwan/viture_virtual_display).
**3D side-by-side.** Switch the glasses to their 3D mode (3840x1080) and Rift Play renders the virtual screen for each eye with stereo parallax, so it floats at a real distance. Set it with **3D Depth** and **3D Distance**, or toggle it from the quick bar.

PlayStation Remote Play streams up to 1080p 60 fps (the console doesn't offer 4K over Remote Play). The glasses show 1080p per eye, so the stream is used at full resolution; on 120 Hz glasses or panels each frame is shown with lower lag.

---

## Install

1. Download `RiftPlay-aarch64.flatpak` from the [latest release](../../releases/latest).
2. On the RP6, switch to **Desktop Mode** and open a terminal in the download folder:
   ```bash
   flatpak install --user RiftPlay-aarch64.flatpak
   ```
3. Add it to Steam as a **non‑Steam game** with the command:
   ```
   flatpak run io.github.riftplay.RiftPlay
   ```
4. Go back to Game Mode, launch Rift Play and register your console
   (settings are separate from chiaki-ng, so you need to register once).

**Recommended settings:** Hardware decoder: `auto` · Renderer: Vulkan · Resolution: 1080p · FPS: 60.

### Steam Deck (experimental)

There is also a separate x86_64 build for the Steam Deck, released as **Rift Play Deck**
(tags `deck-v*`, see [Releases](../../releases)). Same steps as above, but download
`RiftPlay-x86_64.flatpak` from the newest Deck release and install it in Desktop Mode with
`flatpak install --user RiftPlay-x86_64.flatpak`. It decodes through VA-API on the Deck's
AMD GPU and is compiled for `x86-64-v3`, tuned for the Deck's Zen 2 CPU, so it needs an
x86 CPU with AVX2 (roughly 2015 or newer). The Snapdragon tuning only applies to the RP6 build. The x86_64 bundle does not
update through `flatpak update` yet: install the new bundle from each release.

### Reporting a problem

Start a stream, close it, then attach the newest file from the `log` folder under
`~/.var/app/io.github.riftplay.RiftPlay/data/` to an [issue](../../issues).
The log says which decoder was picked (`v4l2m2m`, software, …).

---

## Build from source

The release builds are produced by GitHub Actions on native ARM runners
(see [`.github/workflows/build.yml`](.github/workflows/build.yml)).
To build locally on an aarch64 machine (or x86_64 with `qemu-user-static`):

```bash
flatpak install --user flathub org.kde.Sdk//6.11 org.kde.Platform//6.11 io.qt.qtwebengine.BaseApp//6.11
flatpak-builder --user --arch=aarch64 --force-clean --repo=repo build-dir flatpak/io.github.riftplay.RiftPlay.yaml
flatpak build-bundle --arch=aarch64 repo RiftPlay-aarch64.flatpak io.github.riftplay.RiftPlay
```

## ☕ Support

This project is free and made in my spare time. If it helped you, a donation keeps me updating it, fixing it on new ArmadaOS / Proton / FEX / Mesa versions and starting new ports for ARM64 Linux handhelds:

<a href="https://paypal.me/jebbasta/5USD"><img src="https://img.shields.io/badge/Donate-%245-00457C?style=for-the-badge&logo=paypal&logoColor=white" alt="Donate $5"></a> <a href="https://paypal.me/jebbasta/10USD"><img src="https://img.shields.io/badge/Donate-%2410-00457C?style=for-the-badge&logo=paypal&logoColor=white" alt="Donate $10"></a> <a href="https://paypal.me/jebbasta/15USD"><img src="https://img.shields.io/badge/Donate-%2415-00457C?style=for-the-badge&logo=paypal&logoColor=white" alt="Donate $15"></a> <a href="https://paypal.me/jebbasta"><img src="https://img.shields.io/badge/Any%20amount-PayPal-0079C1?style=for-the-badge&logo=paypal&logoColor=white" alt="Donate any amount"></a>

A ⭐ or a bug report with logs helps too. Thank you! 💜

🇮🇹 Ti è stato utile? Puoi supportarmi su [paypal.me/jebbasta](https://paypal.me/jebbasta).

---

## Credits & license

Rift Play is a fork of [**chiaki-ng**](https://github.com/chiaki-ng/chiaki-ng) by Street Pea and
contributors, itself based on [Chiaki](https://git.sr.ht/~thestr4ng3r/chiaki) by Florian Märkl.
All the hard work on the Remote Play protocol is theirs. The original README is kept in
[`README.chiaki-ng.md`](README.chiaki-ng.md).

Rift Play is developed with the help of [Claude Code](https://claude.com/claude-code).

Licensed under the **GNU Affero General Public License v3.0** — see [`COPYING`](COPYING) and [`LICENSES/`](LICENSES).

Rift Play is not affiliated with, endorsed by, or connected to Sony Interactive Entertainment,
Retroid, or the ArmadaOS project. "PlayStation", "PS4" and "PS5" are trademarks of
Sony Interactive Entertainment Inc.
