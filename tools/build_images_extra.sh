#!/bin/bash
# Build only the given one-shot images (extra candidates), leaving the rest of the set alone.
# usage: build_images_extra.sh NAME:EXTRA_CMDLINE [...]
set -e
cd /root/hakios/xnuloader
KERNEL=/root/hakios/prebuilt/hakios-kernel
RAMDISK=/root/hakios/userland/root.apfs
MU=/root/hakios/Mu-Silicium
OUT=/mnt/c/hakios-deps/ace7p

build() { # build NAME EXTRA_CMDLINE
    local name=$1 extra=$2
    python3 mkpayload.py -o /root/$name.bin loader.efi=loader.efi kernel=$KERNEL ramdisk=$RAMDISK \
        --cmdline "-v cpus=8 $extra"
    cp -f /root/$name.bin $MU/Resources/Payloads/ace7p-loader.xnup
    ( cd $MU && source /root/hakios/venv/bin/activate && python3 build_uefi.py -d ace7p -r RELEASE > /root/uefi_img_build.log 2>&1 ) || {
        tail -20 /root/uefi_img_build.log; exit 1; }
    cp -f $MU/Mu-ace7p.img $OUT/$name.img
    echo "$name.img: $(stat -c %s $OUT/$name.img) bytes  (cmdline: -v cpus=8 $extra)"
}

for arg in "$@"; do
    build "${arg%%:*}" "${arg#*:}"
done
# put the resident-USB payload back, so the tree matches boot-usb.img again
cp -f /root/usb-payload2.bin $MU/Resources/Payloads/ace7p-loader.xnup
echo "done: images in $OUT"
