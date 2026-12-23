# Usage: powershell -File run_headless.ps1 <script.py> <result.json> <log>
# Runs one test script in a windowless Editor and waits until the result file exists and the Editor has exited.
# Take Notes/producer/locks/editor.lock BEFORE calling this; delete it AFTER.
param([string]$Script, [string]$Result, [string]$Log, [int]$TimeoutSec = 900)
if (Test-Path $Result) { Remove-Item $Result -Force }
$a = @('F:\UnrealProjects\Nomads\nomads_v1\nomads_v1.uproject', '/Game/Maps/Lvl_Gym',
  "-ExecCmds=`"py $Script`"", '-RenderOffscreen', '-ResX=1920', '-ResY=1080', '-unattended', '-nosplash', '-nosound', '-NoSteam',
  "-abslog=$Log", '-stdout', '-FullStdOutLogOutput')
$p = Start-Process "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList $a -PassThru -WindowStyle Hidden
$t = 0
while ($t -lt $TimeoutSec -and -not $p.HasExited) { Start-Sleep 3; $t += 3 }
if (-not $p.HasExited) { Stop-Process $p.Id -Force; "TIMEOUT: Editor killed after $TimeoutSec s" } else { "Editor exited after ~$t s" }
if (Test-Path $Result) { "result file exists" } else { "NO result file" }
