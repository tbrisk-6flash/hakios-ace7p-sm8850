#!/usr/bin/env python3
"""Clean the platform back up for a normal boot image and build the day's final kernel image.

Removed from the FV lists: all the MarkerDxe debug probes (they paint green blocks on the screen during boot)
and the FaultHookDxe used to debug ClockDxe. Kept: the memory-map additions (GCC and the other clock
controller windows), which are a real fix and do not hurt.

Then builds a plain kernel image (loader + kernel + ramdisk, cmdline -v cpus=8 hv_wdt_pet=1) - the image to
boot today - and leaves it as boot-latest.img.
"""
import os, re, subprocess, sys

MU = '/root/hakios/Mu-Silicium'
APRIORI = MU + '/Platforms/OnePlus/ace7pPkg/Include/APRIORI.inc'
DXE = MU + '/Platforms/OnePlus/ace7pPkg/Include/DXE.inc'
DSCINC = MU + '/Silicon/Silicium/SiliciumPkg/SiliciumPkg.dsc.inc'

def strip_lines(path, patterns, backup_suffix):
    s = open(path, encoding='utf-8').read()
    orig = s
    lines = s.split('\n')
    kept = [ln for ln in lines if not any(p in ln for p in patterns)]
    if len(kept) != len(lines):
        open(path + backup_suffix, 'w', encoding='utf-8').write(orig)
        open(path, 'w', encoding='utf-8').write('\n'.join(kept))
        print(f'{os.path.basename(path)}: removed {len(lines) - len(kept)} debug driver line(s)')
    else:
        print(f'{os.path.basename(path)}: nothing to remove')

PATTERNS = ['MarkerDxe/Marker', 'FaultHookDxe/FaultHook']
for p in (APRIORI, DXE):
    strip_lines(p, PATTERNS, '.bak-clean')

# leave the DSC component registration alone: modules not in the FV are simply not built into it, but the
# entries for markers/fault hook are inert; removing them is optional and risks touching more build files.

# build the plain kernel image
cmds = [
    'cd /root/hakios/xnuloader && python3 mkpayload.py -o /root/k77.bin loader.efi=loader.efi '
    'kernel=/root/hakios/prebuilt/hakios-kernel ramdisk=/root/hakios/userland/root.apfs '
    '--cmdline "-v cpus=8 hv_wdt_pet=1"',
    'cp -f /root/k77.bin ' + MU + '/Resources/Payloads/ace7p-loader.xnup',
    'cd ' + MU + ' && . /root/hakios/venv/bin/activate && python3 build_uefi.py -d ace7p -r RELEASE > /root/uefi_k77.log 2>&1',
    'cp -f ' + MU + '/Mu-ace7p.img /mnt/c/hakios-deps/ace7p/Mu-ace7p-k77.img',
    'cp -f /mnt/c/hakios-deps/ace7p/Mu-ace7p-k77.img /mnt/c/hakios-deps/ace7p/boot-latest.img',
    'stat -c %s /mnt/c/hakios-deps/ace7p/Mu-ace7p-k77.img',
]
for c in cmds:
    r = subprocess.run(['bash', '-lc', c])
    if r.returncode != 0:
        print('FAILED:', c)
        try:
            print(open('/root/uefi_k77.log').read()[-5000:])
        except OSError:
            pass
        sys.exit(1)
print('built Mu-ace7p-k77.img and set it as boot-latest.img')
