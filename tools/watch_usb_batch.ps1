# watch_usb_batch.ps1 -- run the USB bring-up experiment images one after another, unattended.
#
# Waits for the phone in fastboot (or for Android on adb: asks that for the bootloader), boots the next
# test image, and watches the USB bus: the experiment succeeded if a fastboot device answering
# "product: xnuloader" shows up (the resident loader is running). Each test image is built to cold-reset
# after 40 s without a host, which hands the phone back to the bootloader for the next one. Nothing is
# flashed.
param(
    [int]$Minutes = 300,
    [string[]]$Images = @(
        'C:\hakios-deps\ace7p\usbev1.img',
        'C:\hakios-deps\ace7p\usbev2.img',
        'C:\hakios-deps\ace7p\usbev3.img',
        'C:\hakios-deps\ace7p\usbev4.img',
        'C:\hakios-deps\ace7p\usbev5.img',
        'C:\hakios-deps\ace7p\usbev6.img'
    )
)
$ErrorActionPreference = 'Continue'
$FB = 'C:\hakios-deps\platform-tools\fastboot.exe'
$ADB = 'C:\hakios-deps\platform-tools\adb.exe'
$Log = 'C:\Users\Administrator\Doubao\chats\2026-11-08\new-chat-1\artifacts\a7-test\usb-batch.log'
New-Item -ItemType Directory -Force -Path (Split-Path $Log) | Out-Null
function Log([string]$m) {
    $line = '[{0}] {1}' -f (Get-Date).ToString('HH:mm:ss'), $m
    $line | Out-File -FilePath $Log -Append -Encoding utf8
    Write-Host $line
}
function FB-Devices { ((& $FB devices 2>&1) -join "`n") }
function ADB-Devices { ((& $ADB devices 2>&1) -join "`n") }
function Has-900E { [bool](Get-PnpDevice -PresentOnly -ErrorAction SilentlyContinue | Where-Object { $_.InstanceId -match '900E' }) }
function FB-GetVar([string]$name, [int]$timeoutSec = 8) {
    $o1 = [System.IO.Path]::GetTempFileName(); $o2 = [System.IO.Path]::GetTempFileName()
    try {
        $p = Start-Process -FilePath $FB -ArgumentList @('getvar', $name) -NoNewWindow -PassThru `
            -RedirectStandardOutput $o1 -RedirectStandardError $o2
        if (-not $p.WaitForExit($timeoutSec * 1000)) { try { $p.Kill() } catch { }; return '' }
        return ((Get-Content -LiteralPath $o1 -Raw -ErrorAction SilentlyContinue) + '' +
                (Get-Content -LiteralPath $o2 -Raw -ErrorAction SilentlyContinue) + '')
    } catch { return '' } finally {
        Remove-Item -LiteralPath $o1, $o2 -Force -ErrorAction SilentlyContinue
    }
}
function Adb-Reboot-Bootloader {
    $d = ADB-Devices
    if ($d -match "`tdevice") {
        Log 'android on adb: asking it for the bootloader'
        ((& $ADB reboot bootloader 2>&1) -join ' ') | ForEach-Object { if ($_) { Log ('adb: ' + $_) } }
        Start-Sleep -Seconds 8
        return $true
    }
    return $false
}

Log ('usb batch start: ' + $Images.Count + ' images, up to ' + $Minutes + ' minutes')
$deadline = (Get-Date).AddMinutes($Minutes)
$results = @()
for ($i = 0; $i -lt $Images.Count; $i++) {
    $img = $Images[$i]
    $name = [System.IO.Path]::GetFileName($img)
    if (-not (Test-Path -LiteralPath $img)) { Log ($name + ': missing, skipped'); continue }

    # 1. wait until the phone is in fastboot
    $got = $false
    while ((Get-Date) -lt $deadline) {
        if ((FB-Devices) -match 'fastboot') { $got = $true; break }
        if (Has-900E) { Log 'phone is in crash-dump mode (900E): needs a physical power cycle, stopping'; $got = $false; break }
        Adb-Reboot-Bootloader | Out-Null
        Start-Sleep -Seconds 5
    }
    if (-not $got) { Log 'no fastboot device: stopping the batch'; break }

    # 2. boot the test image
    Start-Sleep -Seconds 2
    Log ($name + ': fastboot boot')
    $out = ((& $FB boot $img 2>&1) -join ' | ')
    Log ('fastboot boot: ' + $out)
    if ($out -match 'FAILED') { Log ($name + ': boot was refused, next'); continue }

    # 3. wait for the device to disappear (the phone reboots into the image)
    $deadline2 = (Get-Date).AddSeconds(20)
    while ((Get-Date) -lt $deadline2) {
        if (-not ((FB-Devices) -match 'fastboot')) { break }
        Start-Sleep -Milliseconds 800
    }

    # 4. watch for the resident loader on USB, or for the test image to give the phone back
    $ok = $false
    $deadline2 = (Get-Date).AddSeconds(150)
    $sawAgain = $false
    $adbSeen = $false
    $tBoot = Get-Date
    while ((Get-Date) -lt $deadline2) {
        if (Has-900E) { Log ($name + ': phone crashed to 900E during the test'); break }
        $d = FB-Devices
        if ($d -match 'fastboot') {
            $sawAgain = $true
            $prod = FB-GetVar 'product'
            if ($prod -match 'xnuloader') { $ok = $true; break }
        }
        if (-not $adbSeen) {
            $ad = ADB-Devices
            if ($ad -match "`tdevice") {
                $adbSeen = $true
                Log ($name + ': android came back ' + [int]((Get-Date) - $tBoot).TotalSeconds + ' s after the boot was sent')
                break
            }
        }
        Start-Sleep -Seconds 2
    }
    if ($ok) {
        Log ($name + ': SUCCESS - the resident loader answered product: xnuloader')
        $results += "$name OK"
        break
    }
    Log ($name + ': no loader on USB (device came back: ' + $sawAgain + ')')
    $results += "$name failed"
    if (Has-900E) { Log 'stopping: crash-dump mode needs a physical power cycle'; break }

    # 5. after the 40 s reset the phone should be in fastboot again; wait for it (or ask Android)
    $deadline2 = (Get-Date).AddSeconds(180)
    $back = $false
    while ((Get-Date) -lt $deadline2) {
        if ((FB-Devices) -match 'fastboot') { $back = $true; break }
        if (Has-900E) { break }
        Adb-Reboot-Bootloader | Out-Null
        Start-Sleep -Seconds 5
    }
    if (-not $back) { Log 'the phone did not come back to fastboot: stopping the batch'; break }
}
Log ('usb batch end: ' + ($results -join ', '))

