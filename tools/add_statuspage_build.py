#!/usr/bin/env python3
"""Add the HakiOS boot status page (bsd/dev/hakios.status.c) to the kernel, build it, and make a k78 image
whose cmdline turns it on (statuspage=1).

Touches:
  bsd/conf/files                     add the new source as a standard file
  osfmk/console/video_console.h      declare hakios_status_mode
  osfmk/console/video_console.c      vcputc_options: paint nothing while the status page owns the screen
"""
import os, shutil, subprocess, sys

XNU = '/root/hakios/xnu-src/xnu-8796.121.2'
SRC = '/mnt/c/Users/Administrator/Doubao/chats/2026-11-08/new-chat-1/tools/hakios.status.c'
DST = XNU + '/bsd/dev/hakios.status.c'

shutil.copyfile(SRC, DST)
print('installed bsd/dev/hakios.status.c')

# 1. bsd/conf/files
p = XNU + '/bsd/conf/files'
s = open(p, encoding='utf-8').read()
if 'hakios.status.c' not in s:
    anchor = 'bsd/dev/hakios.platform.c                standard\n'
    if anchor not in s:
        sys.exit('anchor in bsd/conf/files not found')
    shutil.copyfile(p, p + '.bak-status')
    s = s.replace(anchor, anchor + 'bsd/dev/hakios.status.c                  standard\n', 1)
    open(p, 'w', encoding='utf-8').write(s)
    print('bsd/conf/files: added hakios.status.c')

# 2. video_console.h: declare the mode flag
p = XNU + '/osfmk/console/video_console.h'
s = open(p, encoding='utf-8').read()
if 'hakios_status_mode' not in s:
    anchor = 'void vcputc(char);\n'
    if anchor not in s:
        sys.exit('video_console.h anchor not found')
    shutil.copyfile(p, p + '.bak-status')
    s = s.replace(anchor, anchor + '\nextern int hakios_status_mode;   /* the HakiOS boot status page owns the screen */\n', 1)
    open(p, 'w', encoding='utf-8').write(s)
    print('video_console.h: declared hakios_status_mode')

# 3. video_console.c: stop painting while the page is up
p = XNU + '/osfmk/console/video_console.c'
s = open(p, encoding='utf-8').read()
if 'if (hakios_status_mode)' not in s:
    anchor = '''void
vcputc_options(char c, __unused bool poll)
{
	if (gc_initialized && gc_enabled) {
'''
    if anchor not in s:
        sys.exit('vcputc_options anchor not found')
    shutil.copyfile(p, p + '.bak-status')
    s = s.replace(anchor, '''void
vcputc_options(char c, __unused bool poll)
{
	if (hakios_status_mode) {
		return;         /* the boot status page owns the screen */
	}
	if (gc_initialized && gc_enabled) {
''', 1)
    open(p, 'w', encoding='utf-8').write(s)
    print('video_console.c: console painting suppressed while the page is up')

# 4. build the kernel
r = subprocess.run(['bash', '-lc', 'cd /root/hakios && bash xnu-build.sh -j16 > /root/k_build_status.log 2>&1; echo EXIT=$?; grep -c "error:" /root/k_build_status.log; ls -l xnu-src/xnu-8796.121.2/BUILD/obj/DEVELOPMENT_ARM64_BCM2837/mach.development.bcm2837'])
if r.returncode != 0:
    sys.exit('kernel build failed')
log = open('/root/k_build_status.log', errors='replace').read()
if ' error:' in log:
    for ln in log.split('\n'):
        if ' error:' in ln:
            print(ln)
    sys.exit('kernel build has errors')
print('kernel built')

# 5. copy the kernel where the image builder takes it from
subprocess.run(['bash', '-lc',
    'cp -f /root/hakios/xnu-src/xnu-8796.121.2/BUILD/obj/DEVELOPMENT_ARM64_BCM2837/mach.development.bcm2837 '
    '/root/hakios/prebuilt/hakios-kernel && ls -l /root/hakios/prebuilt/hakios-kernel'], check=True)

# 6. build the k78 image with the status page on
cmds = [
    'cd /root/hakios/xnuloader && python3 mkpayload.py -o /root/k78.bin loader.efi=loader.efi '
    'kernel=/root/hakios/prebuilt/hakios-kernel ramdisk=/root/hakios/userland/root.apfs '
    '--cmdline "-v cpus=8 hv_wdt_pet=1 statuspage=1"',
    'cp -f /root/k78.bin /root/hakios/Mu-Silicium/Resources/Payloads/ace7p-loader.xnup',
    'cd /root/hakios/Mu-Silicium && . /root/hakios/venv/bin/activate && python3 build_uefi.py -d ace7p -r RELEASE > /root/uefi_k78.log 2>&1',
    'cp -f /root/hakios/Mu-Silicium/Mu-ace7p.img /mnt/c/hakios-deps/ace7p/Mu-ace7p-k78.img',
    'cp -f /mnt/c/hakios-deps/ace7p/Mu-ace7p-k78.img /mnt/c/hakios-deps/ace7p/boot-latest.img',
    'stat -c %s /mnt/c/hakios-deps/ace7p/Mu-ace7p-k78.img',
]
for c in cmds:
    r = subprocess.run(['bash', '-lc', c])
    if r.returncode != 0:
        print('FAILED:', c)
        try:
            print(open('/root/uefi_k78.log').read()[-4000:])
        except OSError:
            pass
        sys.exit(1)
print('built Mu-ace7p-k78.img (status page) and set it as boot-latest.img')
