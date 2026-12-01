## Rift Play v0.5.2

**DualSense lightbar driven by the game, in Game Mode too**
- The lightbar shows exactly what the game sends, like on the PS5 (for example red and blue flashing during a police chase). Rift Play adds no effects of its own.
- If Steam Input is holding the controller, the colour is sent to the DualSense directly, the same way as the adaptive triggers.

**Cleaner HD haptics**
- The console's legacy rumble is no longer sent to the DualSense on top of the HD haptics (directly or through Steam's virtual pad). The game's vibration comes through on its own, without a generic buzz mixed in.
- A handheld's built-in controls emulated as a "DualSense" (the ArmadaOS controller setting) are no longer mistaken for the real controller. Tip: set the RP6 controls to Xbox when you play with a DualSense.

## Rift Play v0.5.0 (included)

**DualSense, every feature, also in Game Mode**
- **Game Mode now gets the real DualSense.** Before, Steam Input hid it behind a virtual pad with no adaptive triggers, HD haptics, gyro, touchpad or lightbar. Rift Play now uses the controller directly and leaves out Steam's duplicate. Nothing to set up.
- **HD haptics over Bluetooth**: real voice-coil haptics from the PS5, not rumble emulation. You can connect the DualSense wirelessly and keep the USB-C port for VITURE glasses.
- **Adaptive triggers** pass every effect the game sends unchanged (multi-level resistance, weapon triggers, vibrating triggers). They're also sent directly to the controller if Steam is holding on to it.

**Fixed**
- **Green band at the bottom with 720p streams**: the RP6's hardware decoder adds padding rows to each frame, which are now trimmed.

## Rift Play v0.4.3 (included)

**Quick bar that actually opens**
- Swipe in from the **top or the bottom** edge of the screen while streaming. It now also works when gamescope (Game Mode) delivers the touchscreen as a mouse, the most likely reason the swipe did nothing before. The starting area is larger too.
- New **Menu** button (the full stream menu) and **Exit** button (ends the stream) in the quick bar.
- No controller shortcut is involved, so nothing you press in a game can open it by accident.

**3D side-by-side for XR glasses**
- Switch the glasses to 3D mode (3840x1080) and the virtual screen gets real stereo depth: each eye gets its own view at full 1080p, with parallax that places the screen at a distance. Head tracking works the same way.
- *Settings → Display & XR*: **3D Depth** and **3D Distance**. There's also a **3D** button in the quick bar.

Note: PlayStation Remote Play streams at up to 1080p 60 fps. 4K isn't offered by the console over Remote Play.

## Rift Play v0.4.2 (included)

**Full 3DoF head tracking for XR glasses**
- **360° anchoring**: the screen stays at its place in space all the way around you. When you look away it leaves your view, and when you turn back it reappears exactly where you left it. Before, it got stuck at the edge of the view.
- **Head tilt (roll)**: tilt your head and the screen stays level, rotated on the GPU by libplacebo with clean black edges.
- **Correct perspective**: the screen's edges are projected through the glasses' optics, so it moves naturally as you turn your head.
- **Smooth Follow** now also works across a full turn, and levels the tilt.

Includes v0.4.1 (built-in VITURE head tracking, automatic XR mode when the glasses are plugged in) and v0.4.0 (120 Hz Smooth presentation, OLED true black, burn-in protection, redesigned settings).

Update: download `RiftPlay-aarch64.flatpak` and run `flatpak install --user -y RiftPlay-aarch64.flatpak`. Your consoles and settings are kept.
