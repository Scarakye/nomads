# QA: one script in a windowless Editor on any level, in the folder this file is in (the test copy, when it runs there). Caller holds editor.lock.
# Usage: powershell -NoProfile -ExecutionPolicy Bypass -File run_ed.ps1 -Script <py> -Log <log> [-Level /Game/Maps/Lvl_Gym] [-TimeoutSec 900]
# Environment variables (NOMADS_RESULT, NOMADS_CASES ...) are inherited by the Editor. Waits until the Editor has exited.
param([string]$Script, [string]$Log, [string]$Level = '/Game/Maps/Lvl_Gym', [int]$TimeoutSec = 900)
$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$a = @("$root\nomads_v1\nomads_v1.uproject", $Level, "-ExecCmds=`"py $Script`"", '-RenderOffscreen', '-ResX=1280', '-ResY=720',
  '-unattended', '-nosplash', '-nosound', '-NoSteam', "-abslog=$Log", '-stdout', '-FullStdOutLogOutput')
$p = Start-Process "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList $a -PassThru -WindowStyle Hidden
$t = 0
while ($t -lt $TimeoutSec -and -not $p.HasExited) {
  Start-Sleep 3; $t += 3
  if ((Test-Path $Log) -and (Select-String -Path $Log -Pattern 'LogPython: Error: Traceback' -Quiet) -and $t -gt 60) { }
}
if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force; "TIMEOUT after $t s" } else { "exited after ~$t s" }
