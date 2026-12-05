# Peripheral register access on this boot chain (measured)

The `fastboot boot` chain runs HakiOS inside an APSS VM whose peripheral permissions were not configured the
way a stock Android boot would configure them. What was measured on hardware:

| Experiment | Result |
|---|---|
| kernel writes a display GDSCR (DISPCC) | `900E` crash-dump |
| vendor `ClockDxe` restored in UEFI (GCC access) | `900E` after ~15 s |
| EL1 exception hook installed before `ClockDxe` | the fault is not caught at EL1 → hypervisor-level kill |
| loader writes USB clocks in GCC (`usbclock=2`) | `900E` ~40 s later (delayed SError) |
| kernel reads the TLMM pin configuration | `900E`; the loader doing the same read also ends in `900E` |
| kernel writes a display controller register (k74b) | `900E` |

Conclusion: GCC/TLMM (and likely other protected blocks) are not reachable by the APSS VM on this chain.
Touch (S3910), USB and the GPU therefore need the VM's peripheral permissions fixed first (SCM/hypervisor
assign), which is platform work, not driver work. Framebuffer memory and the loader's storage path are fine.

**TLMM trap**: the vendor DTS says `pinctrl@f000000`, but the real base is `0x0f100000` (GPIO n at
`0x100000 + 0x1000*n`). Reading the vendor base hangs the bus and resets the chip — confirmed both by the
vendor-DT experiment and by the UniXNU Kaanapali notes.
