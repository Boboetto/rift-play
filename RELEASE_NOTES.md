## Rift Play v0.4.0

**120 Hz and OLED**
- New **Smooth** frame presentation (Vulkan Mailbox): no tearing, and each frame reaches the screen at the next refresh — about 8 ms sooner at 120 Hz. VSync and Lowest latency are still available.
- The Display page shows the current screen and refresh rate, and explains how to switch to 120 Hz in Game Mode.
- **OLED True Black** theme (on by default): pure black backgrounds on the home screen, settings and dialogs.
- **Burn-in Protection**: after 45 seconds without input the top bar and hints dim, and the layout drifts by a few pixels every minute.

**XR glasses (VITURE, XREAL, Rokid, RayNeo)**
- **XR Mode**: the stream becomes a floating virtual screen with adjustable size and height (black is see-through on the glasses).
- **Head tracking**: with [XRLinuxDriver](https://github.com/wheaney/XRLinuxDriver) installed, the screen can stay **Anchored** in space or **Smooth Follow** your head. **Recenter** is in the settings and in the swipe-down quick bar.

**New settings**
- Redesigned settings: sections on the left, options on the right, L1 / R1 to switch section.
- New **Display & XR** section that also collects the PS button combo, the touch quick bar, Wi-Fi Saver and TV Quality Boost.
- `--open-settings` launch option.

Update: download `RiftPlay-aarch64.flatpak` and run `flatpak install --user -y RiftPlay-aarch64.flatpak`. Your consoles and settings are kept.
