# System

A dmodOS application that shows CPU activity, allocator memory, mounted volumes,
available modules, and firmware information. PhoneUI opens System in a display
rent. The 480 × 700 view fits the portrait Elecrow launcher.

- CPU activity is measured from the counters of DMOSI threads. 100% corresponds
  to one fully occupied core. The graph shows the most recent 16 samples.
- Memory covers the heaps exposed by dmheap, including their largest free blocks.
- Mounted volumes use the optional DMFSI allocation statistics through
  `dmvfs_statfs`. The app reports an unavailable statistic if a driver does not
  provide it.
- Modules come from DMOD's module iterator. Each row has a version and reports
  whether a context of that name is loaded.

Build with the dmod SDK or build from source with CMake. Installation on the SD
card uses the existing PhoneUI layout, with `bin/system.dmfc`,
`icons/system.dmvi` and `views/system/` at the mount root.

The view can be regenerated with `python3 scripts/gen_view.py > views/system.html`.
