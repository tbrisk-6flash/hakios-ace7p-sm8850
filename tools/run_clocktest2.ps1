# run_clocktest2.ps1 -- send the ClockDxe + GCC-memory-map test image as soon as the phone is in fastboot.
# Success = fastboot device answering product "xnuloader"; failure = stays black/hangs or lands in 900E.
$images = @('C:\hakios-deps\ace7p\clocktest-usb2.img')
& 'C:\Users\Administrator\Doubao\chats\2026-11-08\new-chat-1\tools\watch_usb_batch.ps1' -Minutes 120 -Images $images
