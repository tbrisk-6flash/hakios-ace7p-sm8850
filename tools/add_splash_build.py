#!/usr/bin/env python3
"""Rewrite the HakiOS screen code with the boot splash + richer final page, add the driver-list getter, build the
kernel and a QEMU-testable payload; QEMU screenshots check both pages before the phone is involved.
"""
import subprocess, sys

XNU = '/root/hakios/xnu-src/xnu-8796.121.2'
SRC = '/mnt/c/Users/Administrator/Doubao/chats/2026-11-08/new-chat-1/tools/hakios.status.c'

# 1. the new screen code
subprocess.run(['cp', '-f', SRC, XNU + '/bsd/dev/hakios.status.c'], check=True)
print('installed the new bsd/dev/hakios.status.c')

# 2. the driver-list getter in hakios.platform.c
p = XNU + '/bsd/dev/hakios.platform.c'
s = open(p, encoding='utf-8').read()
if 'hakios_drivers(void)' not in s:
    anchor = 'static char hakios_drivers_string[] = HAKIOS_DRIVERS_LIST;\n'
    if anchor not in s:
        sys.exit('drivers string anchor not found')
    import shutil
    shutil.copyfile(p, p + '.bak-driversgetter')
    s = s.replace(anchor, anchor + '''
const char *
hakios_drivers(void)
{
	return hakios_drivers_string;
}
''', 1)
    open(p, 'w', encoding='utf-8').write(s)
    print('hakios.platform.c: hakios_drivers() added')

# 3. build the kernel
subprocess.run(['bash', '-lc', 'cd /root/hakios && bash xnu-build.sh -j16 > /root/k_build_splash.log 2>&1; true'])
log = open('/root/k_build_splash.log', errors='replace').read()
errs = [ln for ln in log.split('\n') if ' error:' in ln]
if errs:
    for ln in errs:
        print(ln)
    sys.exit('kernel build has errors')
print('kernel built')
subprocess.run(['bash', '-lc',
    'cp -f ' + XNU + '/BUILD/obj/DEVELOPMENT_ARM64_BCM2837/mach.development.bcm2837 /root/hakios/prebuilt/hakios-kernel'], check=True)

# 4. QEMU payload: splash is quick to see there (3 s / 10 s)
subprocess.run(['bash', '-lc',
    'cd /root/hakios/xnuloader && python3 mkpayload.py -o /root/hakios/qemu/payload.bin '
    'kernel=/root/hakios/prebuilt/hakios-kernel ramdisk=/root/hakios/userland/root.apfs '
    '--cmdline "cpus=1 statuspage=1 splash_at=3 statuspage_at=10" --no-version'], check=True)
print('QEMU payload built')
