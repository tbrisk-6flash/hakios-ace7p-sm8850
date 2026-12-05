# watch_stability.ps1 -- keep an eye on the phone that is running the k76 final image.
#
# Every 20 s it looks for the two things a crash leaves behind: the ABL bootloader (fastboot) or
# Qualcomm's crash-dump interface (USB\VID_05C6&PID_900E). While neither appears the phone is alive.
# Writes one line a minute to artifacts\a7-test\stability.log; if one appears, writes it and stops.
param([int]$Minutes = 30)
$FB = 'C:\hakios-deps\platform-tools\fastboot.exe'
$Log = 'C:\Users\Administrator\Doubao\chats\2026-11-08\new-chat-1\artifacts\a7-test\stability.log'
New-Item -ItemType Directory -Force -Path (Split-Path $Log) | Out-Null
function Log([string]$m) {
    $line = "[{0}] {1}" -f (Get-Date).ToString('HH:mm:ss'), $m
    $line | Out-File -FilePath $Log -Append -Encoding utf8
    Write-Host $line
}
Log ("watch start: giving the running image up to $Minutes minutes to show a crash")
$start = Get-Date
$deadline = $start.AddMinutes($Minutes)
$minute = 0
while ((Get-Date) -lt $deadline) {
    Start-Sleep -Seconds 20
    $fb = ((& $FB devices 2>&1) -join ' ')
    $pnp = Get-PnpDevice -PresentOnly -ErrorAction SilentlyContinue | Where-Object { $_.InstanceId -match '900E' }
    $el = [int]((Get-Date) - $start).TotalSeconds
    if ($fb -match 'fastboot') {
        Log "ALIVE ENDED at ${el}s: an ABL fastboot device appeared (reset)"
        Log ('devices: ' + $fb)
        exit 0
    }
    if ($pnp) {
        Log "ALIVE ENDED at ${el}s: Qualcomm crash-dump interface 900E appeared"
        exit 0
    }
    if ($el -ge ($minute + 1) * 60) {
        $minute = [int]($el / 60)
        Log ("alive at ${minute} min (no reset, no 900E)")
    }
}
Log ("watch end: alive for $Minutes minutes with no reset and no crash-dump interface")
