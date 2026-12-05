#!/bin/bash
# QEMU smoke of the k85 kernel: device timings minus hv_wdt_pet (phone-only). Expect the splash and then the
# rotating pages, and no panic.
set -e
Q=/root/hakios/qemu
LOG=/root/qemu-k85-smoke.log
rm -f $LOG
cd $Q
QEMU_TB_MB=1024 timeout 100 qemu-system-aarch64 -M virt,gic-version=3 -cpu cortex-a76 -smp 1 -m 6G \
  -accel tcg,tb-size=1024 \
  -drive if=pflash,format=raw,readonly=on,file=$(ls /usr/share/edk2/aarch64/QEMU_EFI.fd /usr/share/AAVMF/AAVMF_CODE.fd 2>/dev/null | head -1) \
  -drive if=pflash,format=raw,file=vars.fd \
  -drive file=fat:rw:esp,format=raw,if=virtio \
  -device loader,file=payload.bin,addr=0xF0000000,force-raw=on \
  -device ramfb -display none -serial stdio -monitor tcp:127.0.0.1:4444,server,nowait -no-reboot > $LOG 2>&1 || true
echo '--- screens ---'
grep -a 'screens armed\|boot splash\|status pages' $LOG | head -5 || echo NONE
echo '--- panics ---'
grep -a -c 'panic(cpu' $LOG || true
echo '--- tail ---'
tail -2 $LOG
