# System

A dmodOS application that shows CPU activity, allocator memory, mounted volumes,
available modules, and firmware information. PhoneUI opens System in a display
rent. The 480 × 700 view fits the portrait Elecrow launcher (the 480x800 screen, the default one); the 800 × 1120
view is the rent of an 800x1280 screen (e.g. the 8" ESP32-P4 board: `system @screen 800x1280`).

- CPU activity is measured from the counters of DMOSI threads. The graph shows
  16 samples at one-second intervals. With the active core count from dmboot,
  100% represents the total capacity of those cores. The fallback scale uses
  one fully occupied core as 100%.
- Memory covers the heaps exposed by dmheap, including their largest free blocks.
- Mounted volumes use the optional DMFSI allocation statistics through
  `dmvfs_statfs`. The app reports an unavailable statistic if a driver does not
  provide it.
- Modules come from DMOD's module iterator. Tap a row for its source path,
  stored size, loader status and RAM attributed by dmheap to the module and its
  instances.

Build with the dmod SDK or build from source with CMake. Installation on the SD
card uses the existing PhoneUI layout, with `bin/system.dmfc`,
`icons/system.dmvi` and `views/system/` at the mount root.

The views can be regenerated with `python3 scripts/gen_view.py > views/480x800/system.html` and then
`python3 scripts/scale_view.py` (the 800x1280 one, of the 480x800 one).
