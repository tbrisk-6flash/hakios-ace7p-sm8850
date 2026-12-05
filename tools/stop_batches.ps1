# stop_batches.ps1 -- stop any of our watcher processes (not the shell this runs in).
$me = $PID
$procs = Get-CimInstance -ClassName Win32_Process -Filter "Name='powershell.exe'" |
    Where-Object { $_.CommandLine -match '-File\s+.*(watch_usb_batch|watch_and_boot|watch_stability|run_usbclk)' -and $_.ProcessId -ne $me }
foreach ($p in $procs) {
    Write-Host ("killing pid " + $p.ProcessId)
    Stop-Process -Id $p.ProcessId -Force -ErrorAction SilentlyContinue
}
Start-Sleep -Seconds 2
$left = @(Get-CimInstance -ClassName Win32_Process -Filter "Name='powershell.exe'" |
    Where-Object { $_.CommandLine -match '-File\s+.*(watch_usb_batch|watch_and_boot|watch_stability|run_usbclk)' })
Write-Host ("watchers left: " + $left.Count)
& 'C:\hakios-deps\platform-tools\adb.exe' devices 2>&1
& 'C:\hakios-deps\platform-tools\fastboot.exe' devices 2>&1
