# Current Hardware Setup

Describes the physical breadboard wiring currently in place. Updated by the human after each setup change. Claude Code reads this to decide whether a priority item is testable right now.

See `hardware/BREADBOARD_WISHLIST.md` for the catalog of planned setups.

---

## Status: Not yet wired

No hardware is currently connected. First planned setup is **Setup A** from the wishlist (ESC PWM + ultrasound trigger verification, value score 80, ~10 minutes).

Once a setup exists, this file will contain:
- Which setup (A / B / C / D or custom variant)
- Date wired
- Wiring table (analyzer channel ↔ ESP32 pin ↔ signal)
- Any deviations from the wishlist
- USB device paths (which `/dev/ttyUSB*` is which ESP32, which analyzer serial number)
