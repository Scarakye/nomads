# Usage: powershell -NoProfile -ExecutionPolicy Bypass -File run_game.ps1 <script.py> <result.json> <log> [timeout s] [-Alone]
# Runs the game itself (-game, no Editor around it, no window) at 1920x1080 with a Python script. Take editor.lock first (run.sh does).
# Returns only when the game's process is really gone: one that hangs at exit blocks builds and keeps 3 GB.
# -Alone: refuse to start while another Unreal runs (GPU times would be wrong).
param([string]$Script, [string]$Result, [string]$Log, [int]$TimeoutSec = 900, [switch]$Alone)
if ($Alone) {
  $others = @(Get-Process -Name 'UnrealEditor*' -ErrorAction SilentlyContinue)
  if ($others.Count) { "NOT STARTED: another Unreal is running (PID $($others.Id -join ', '))"; exit 2 }
}
if (Test-Path $Result) { Remove-Item $Result -Force }
$a = @('F:\UnrealProjects\Nomads\nomads_v1\nomads_v1.uproject', '/Game/Maps/Lvl_Gym', '-game', '-EnablePython',
  "-ExecCmds=`"py $Script`"", '-RenderOffscreen', '-windowed', '-ForceRes', '-ResX=1920', '-ResY=1080', '-unattended', '-nosplash', '-nosound', '-NoSteam',
  "-abslog=$Log")
$p = Start-Process "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList $a -PassThru -WindowStyle Hidden
$gameId = $p.Id
$t = 0; $grace = 30
while ($t -lt $TimeoutSec -and -not $p.HasExited -and $grace -gt 0) {
  Start-Sleep 1; $t++
  if (Test-Path $Result) { $grace-- }
}
if (-not $p.HasExited) { Stop-Process -Id $gameId -Force -ErrorAction SilentlyContinue; "game PID $gameId stopped after $t s" } else { "game exited after ~$t s" }
# HasExited is already true while the process still frees its memory. Let go of it, then wait until it has left the process list.
$p.Dispose(); $w = 0
while ($w -lt 60 -and (Get-CimInstance Win32_Process -Filter "ProcessId=$gameId")) { Start-Sleep 1; $w++ }
if ($w -ge 60) { "STUCK: PID $gameId never left the process list. Tell the Producer."; exit 3 }
"process gone (+$w s)"
if (Test-Path $Result) { "result file exists" } else { "NO result file" }
exit 0
