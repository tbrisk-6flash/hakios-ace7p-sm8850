# HakiOS on OnePlus Ace 7 Pro (PMS110 / SM8850 "canoe")

Bring-up status, source changes and build scripts for running **HakiOS** (a Darwin/XNU-based system) on the
OnePlus Ace 7 Pro (SM8850, platform codename *canoe*), booted with `fastboot boot` only — no partition is
flashed, nothing on the phone is modified.

This repository carries **only the changes and tooling written for this port**. Upstream projects are used
as-is and are not vendored here:

| Upstream | Used for |
|---|---|
| [HakiOS](https://github.com/oosexgang/hakios) | kernel tree, loader (`xnuloader`), userland, build scripts |
| [apple-oss-distributions/xnu](https://github.com/apple-oss-distributions/xnu) `xnu-8796.121.2` | kernel source |
| [Project Silicium / Mu-Silicium](https://github.com/Project-Silicium/Mu-Silicium) | UEFI firmware platform (`Platforms/OnePlus/ace7pPkg`) |

Proprietary firmware (Qualcomm/OnePlus UEFI binaries, `Binaries/`, device tree blob, modem/GPU firmware)
is **not** included; see `docs/00-hardware-and-prerequisites.md` for how to obtain it from a device you own.

## Working today

* Kernel boots and keeps the panel refreshing (root cause of the original "black screen after ~50 s" was a
  Qualcomm Haven virtual watchdog that was never petted; see `docs/01-screen-watchdog-fix.md`).
* Boot splash (HakiOS wordmark, progress bar, heartbeat) from ~3 s, then four rotating pages from ~48 s:
  BOOT COMPLETE / SYSTEM / BOOT DETAIL / KERNEL LOG (on-screen console, since there is no USB debug channel).
* The BOOT and DETAIL pages show **what init actually reported** (self-check counts, failures by name, how long
  init has been holding), parsed out of the kernel log by `src/kernel/hakios.status.facts.c` -- no userland
  change needed.
* Verified stable for 30+ minutes on hardware.

## Known platform limits (measured, not guessed)

Direct register access to the pin controller (TLMM), the clock controllers (GCC) and other protected
peripherals from the APSS VM is killed by the hypervisor (`900E` crash-dump) on this boot chain. That blocks
touch (Synaptics S3910), USB bring-up and the GPU, and is documented in
`docs/03-peripheral-access-limits.md`. The vendor device tree's TLMM base `0x0f000000` is a trap — the real
base is `0x0f100000`; reading the wrong one resets the chip.

## Build (Linux/WSL, from a HakiOS checkout)

```sh
# 1. kernel: apply src/kernel files + patches/kernel.patch to the HakiOS xnu tree, then
bash xnu-build.sh -j16                      # produces mach.development.bcm2837
cp .../mach.development.bcm2837 prebuilt/hakios-kernel

# 2. loader: apply patches/loader.patch to xnuloader/, then
cd xnuloader && bash build.sh

# 3. payload + UEFI image: apply src/uefi + patches/uefi.patch to Mu-Silicium, then
cd xnuloader && python3 mkpayload.py -o payload.bin loader.efi=loader.efi \
    kernel=/root/hakios/prebuilt/hakios-kernel ramdisk=/root/hakios/userland/root.apfs \
    --cmdline "-v cpus=8 hv_wdt_pet=1 statuspage=1 splash_at=3 statuspage_at=48 page_cycle=8"
cp payload.bin Mu-Silicium/Resources/Payloads/ace7p-loader.xnup
cd Mu-Silicium && python3 build_uefi.py -d ace7p -r RELEASE   # produces Mu-ace7p.img
```

Flash-free test: `fastboot boot Mu-ace7p.img`. Exit from HakiOS: hold power 10–15 s.

## Prebuilt test image

`images/hakios-ace7p-k85-pages.img` (8.5 MB, SHA-256 in `images/SHA256`) is the last hardware-verified
image: HakiOS boot splash (~3 s) then three rotating pages (~48 s): BOOT COMPLETE / SYSTEM / KERNEL LOG.

Test without writing anything to the phone:

```sh
fastboot boot images/hakios-ace7p-k85-pages.img
```

Hold power 10-15 s to leave it.

**Licence note.** This image embeds the phone's own UEFI firmware build (Project Silicium with Qualcomm and
OnePlus vendor binaries) needed to boot on the device. It is provided for personal testing on a device you
own; those vendor components are not covered by this repository's licence and must not be redistributed
commercially. If that matters to you, keep the repository private or publish only the sources and attach the
image as a release asset.

## Layout

```
src/kernel/    new kernel sources (boot screens, touch probe)
src/uefi/      platform files added to Mu-Silicium's ace7p package
patches/       diffs against the upstream trees (kernel, loader, UEFI)
tools/         build / test scripts (image builder, QEMU smoke test, fastboot watcher)
docs/          findings: watchdog fix, screens, peripheral-access limits, touch plan
```

## Licence

This repository's own code is BSD-2-Clause-Patent (`LICENSE`). Files copied from or patched against upstream
projects remain under their own licences (XNU APSL-2.0, Silicium/HakiOS as published upstream).
