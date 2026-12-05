# The "screen freezes / goes black after ~50 s" bug

Symptom: the kernel boots, prints to the framebuffer, then about 50 s later the display stops updating and the
phone drops into Qualcomm crash-dump mode (`USB 05c6:900e`).

Root cause: this SoC has an always-on (Haven) virtual watchdog. The reference Redwood platform petted it, but
the arm64 loader only armed the petting for `platform_redwood`:

```c
/* xnuloader/loader.c, before */
if (PLAT != &platform_redwood) {
    return;             /* no watchdog on other platforms */
}
```

and the kernel only petted it when the boot argument `hv_wdt_pet=1` was present. On Ace 7 Pro the watchdog was
armed (by XBL) but never petted, so it bit ~50 s after handoff: the display stopped because the whole VM was
reset into crash-dump.

Fix: pet the watchdog on every non-QEMU platform (`if (PLAT == &platform_qemu_virt) return;`) and pass
`hv_wdt_pet=1` in the kernel command line. Verified with a 30-minute run (no reset, no 900E).
