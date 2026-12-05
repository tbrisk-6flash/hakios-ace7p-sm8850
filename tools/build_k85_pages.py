#!/usr/bin/env python3
"""Build the final k85 image: boot splash + three rotating pages (boot / system / kernel log), then QEMU-boot
the same kernel with the device timings to be sure nothing panics.
"""
import subprocess, sys

XNU = '/root/hakios/xnu-src/xnu-8796.121.2'
MU = '/root/hakios/Mu-Silicium'
SRC = '/mnt/c/Users/Administrator/Doubao/chats/2026-11-08/new-chat-1/tools/hakios.status.c'

subprocess.run(['cp', '-f', SRC, XNU + '/bsd/dev/hakios.status.c'], check=True)
subprocess.run(['bash', '-lc', 'cd /root/hakios && bash xnu-build.sh -j16 > /root/k_build_k85.log 2>&1; true'])
log = open('/root/k_build_k85.log', errors='replace').read()
errs = [ln for ln in log.split('\n') if ' error:' in ln]
if errs:
    for ln in errs:
        print(ln)
    sys.exit('kernel build errors')
print('kernel built')
subprocess.run(['bash', '-lc',
    f'cp -f {XNU}/BUILD/obj/DEVELOPMENT_ARM64_BCM2837/mach.development.bcm2837 /root/hakios/prebuilt/hakios-kernel'], check=True)

cmds = [
    'cd /root/hakios/xnuloader && python3 mkpayload.py -o /root/k85.bin loader.efi=loader.efi '
    'kernel=/root/hakios/prebuilt/hakios-kernel ramdisk=/root/hakios/userland/root.apfs '
    '--cmdline "-v cpus=8 hv_wdt_pet=1 statuspage=1 splash_at=3 statuspage_at=48 page_cycle=8"',
    f'cp -f /root/k85.bin {MU}/Resources/Payloads/ace7p-loader.xnup',
    f'cd {MU} && . /root/hakios/venv/bin/activate && python3 build_uefi.py -d ace7p -r RELEASE > /root/uefi_k85.log 2>&1',
    'cp -f /root/hakios/Mu-Silicium/Mu-ace7p.img /mnt/c/hakios-deps/ace7p/Mu-ace7p-k85-pages.img',
    'cp -f /mnt/c/hakios-deps/ace7p/Mu-ace7p-k85-pages.img /mnt/c/hakios-deps/ace7p/boot-latest.img',
    'stat -c %s /mnt/c/hakios-deps/ace7p/Mu-ace7p-k85-pages.img',
]
for c in cmds:
    r = subprocess.run(['bash', '-lc', c])
    if r.returncode != 0:
        print('FAILED:', c)
        try:
            print(open('/root/uefi_k85.log').read()[-4000:])
        except OSError:
            pass
        sys.exit(1)
print('built Mu-ace7p-k85-pages.img and set it as boot-latest')

# QEMU smoke with the device arguments (minus hv_wdt_pet, which is phone-only)
subprocess.run(['bash', '-lc',
    'cd /root/hakios/xnuloader && python3 mkpayload.py -o /root/hakios/qemu/payload.bin '
    'kernel=/root/hakios/prebuilt/hakios-kernel ramdisk=/root/hakios/userland/root.apfs '
    '--cmdline "cpus=1 -v statuspage=1 splash_at=3 statuspage_at=12 page_cycle=8" --no-version'], check=True)
subprocess.run(['bash', '-lc', 'bash /mnt/c/Users/Administrator/Doubao/chats/2026-11-08/new-chat-1/tools/qemu_k85_smoke.sh '
                '> /root/qemu_k85_smoke.out 2>&1; tail -10 /root/qemu_k85_smoke.out'])
print('QEMU smoke done')


