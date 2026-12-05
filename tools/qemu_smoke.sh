#!/bin/bash
# QEMU smoke test: boot the kernel as built now under the repo's QEMU machine, console to a log.
# The old stage-0 qemu/payload.bin is kept as payload.bin.orig; the payload with the current kernel and
# the stage-0 ramdisk and command line is put in its place for the run, then restored.
set -e
Q=/root/hakios/qemu
cd /root/hakios/xnuloader
if [ ! -f $Q/payload.bin.orig ]; then cp -f $Q/payload.bin $Q/payload.bin.orig; fi
python3 /mnt/c/Users/Administrator/Doubao/chats/2026-11-08/new-chat-1/tools/extract_ramdisk.py
python3 mkpayload.py -o $Q/payload.bin \
    kernel=/root/hakios/prebuilt/hakios-kernel \
    ramdisk=/root/qemu-hello-ramdisk.bin \
    --cmdline "cpus=1" --no-version
python3 /mnt/c/Users/Administrator/Doubao/chats/2026-11-08/new-chat-1/tools/xnup_info.py $Q/payload.bin
LOG=/root/qemu-smoke.log
rm -f $LOG
cd $Q
QEMU_MEM=4G bash run.sh 150 > $LOG 2>&1 || true
cp -f $Q/payload.bin.orig $Q/payload.bin
echo "log: $LOG ($(stat -c %s $LOG) bytes)"
grep -a -c 'XNULOADER' $LOG || true
grep -a -m3 -n 'Darwin Kernel Version\|kprintf initialized\|hakios-kernel: version' $LOG || true
tail -5 $LOG
