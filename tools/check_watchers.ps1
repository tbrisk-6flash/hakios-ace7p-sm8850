# check_watchers.ps1 -- list our watcher processes and their command lines.
$me = $PID
Get-CimInstance -ClassName Win32_Process -Filter "Name='powershell.exe'" |
    Where-Object { $_.CommandLine -match '-File\s+.*(watch_usb_batch|watch_and_boot|watch_stability|run_usb)' -and $_.ProcessId -ne $me } |
    ForEach-Object { Write-Host ("pid " + $_.ProcessId + ": " + $_.CommandLine) }
Write-Host '--- phone ---'
& 'C:\hakios-deps\platform-tools\fastboot.exe' devices 2>&1
& 'C:\hakios-deps\platform-tools\adb.exe' devices 2>&1
