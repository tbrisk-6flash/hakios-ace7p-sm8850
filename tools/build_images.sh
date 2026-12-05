#!/bin/bash
# Build one-shot `fastboot boot` images: the resident loader with a kernel and the root image, as
# the user's 发镜像.bat boots them. Used for the k74 candidates (no USB session needed to try one).
#
#   Mu-ace7p-k74   a clean kernel (the broken k71 probe is gone), no display keepalive
#   Mu-ace7p-k74a  keepalive: hold the two display power domains on from software, from 5 s
#   Mu-ace7p-k74b  keepalive: power domains + INTF auto-refresh re-arm + INTF engine write, from 5 s
#   Mu-ace7p-k74c  keepalive: INTF auto-refresh re-arm only, from 10 s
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

build Mu-ace7p-k74  ""
build Mu-ace7p-k74a "dispkeep=1 dispkeepat=5"
build Mu-ace7p-k74b "dispkeep=7 dispkeepat=5"
build Mu-ace7p-k74c "dispkeep=2 dispkeepat=10"
build Mu-ace7p-k74d "dispkeep=5 dispkeepat=5"
build Mu-ace7p-k74e "dispkeep=7 dispkeepat=3"
build Mu-ace7p-k74f "dispkeep=7 dispkeepat=2"
build Mu-ace7p-k74g "dispkeep=6 dispkeepat=5"
build Mu-ace7p-k74h "dispkeep=4 dispkeepat=5"
build Mu-ace7p-k74i "loaderkeep=1 loaderkeepat=5"
build Mu-ace7p-k74j "loaderkeep=3 loaderkeepat=5"
build Mu-ace7p-k74k "dispkeep=7 dispkeepat=5 loaderkeep=3 loaderkeepat=5"
build Mu-ace7p-k74m "dispkeep=1 dispkeepat=40"
build Mu-ace7p-k74n "dispkeep=7 dispkeepat=40"
build Mu-ace7p-k74o "loaderkeep=1 loaderkeepat=40"
build Mu-ace7p-k74p "loaderkeep=3 loaderkeepat=40"

# put the resident-USB payload back, so the tree matches boot-usb.img again
cp -f /root/usb-payload2.bin $MU/Resources/Payloads/ace7p-loader.xnup
echo "done: images in $OUT"
