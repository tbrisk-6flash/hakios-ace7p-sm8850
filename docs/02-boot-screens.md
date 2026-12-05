# Boot splash and the rotating status pages

Implemented in `src/kernel/hakios.status.c` (around 500 lines, no graphics stack):

* the framebuffer left by the firmware is plain memory; `struct vc_info` gives its address/stride/depth,
* the kernel's own 8x16 ISO font (`osfmk/console/iso_font.c`) is scaled by whole pixels,
* `osfmk/console/video_console.c` is patched so that, once a page owns the screen, console characters are not
  painted but handed to `hakios_log_char()` instead (8 KiB ring buffer) — that is what the KERNEL LOG page
  shows, and it is the only console available on a phone with the USB stack blocked,
* two timers (thread call, every 500 ms): splash from `splash_at=3`, pages from `statuspage_at=48`, one page
  per `page_cycle=8` seconds.

Boot arguments: `statuspage=1 splash_at=3 statuspage_at=48 page_cycle=8` (`splash=0` keeps the boot log).
