<#
  Plays the packaged .exe by itself with the console command `nomads.JourneyTest` (lane D, build 10) and judges its log lines.
  No clicking, no desktop needed. Usage:
    powershell -ExecutionPolicy Bypass -File Notes\build-tests\Test-Build.ps1 [-Exe <nomads_v1.exe>] [-OutDir <folder>] [-TimeoutSec 600] [-Windowed]
  Exit 0 = every check passed. One PASS/FAIL line per check. Evidence: <OutDir>\game.log (+ the screenshots JourneyTest takes, in the exe's Saved\Screenshots).
  The game is closed at -TimeoutSec if it hangs (that is a FAIL).
#>
param(
  [string]$Exe = 'F:\UnrealProjects\NomadsBuilds\Latest\Windows\nomads_v1.exe',
  [string]$OutDir = 'F:\UnrealProjects\NomadsBuilds\logs\last.test',
  [int]$TimeoutSec = 600,
  [switch]$Windowed   # default is off-screen (-RenderOffscreen); use this if off-screen rendering fails in the packaged build
)
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force $OutDir | Out-Null
$log = Join-Path $OutDir 'game.log'; Remove-Item $log -ErrorAction SilentlyContinue
$fail = 0
function Report($step, $ok, $evidence) { if (-not $ok) { $script:fail++ }; '{0,-5} {1}  {2}' -f $(if ($ok) {'PASS'} else {'FAIL'}), $step, $evidence }

$a = @('-ExecCmds="nomads.JourneyTest"','-log',"-abslog=$log",'-nosound','-NoSteam','-nosplash','-unattended','-ResX=1280','-ResY=720')
$a += if ($Windowed) { '-windowed','-WinX=0','-WinY=0' } else { '-RenderOffscreen' }
$proc = Start-Process $Exe -PassThru -ArgumentList $a
$t = 0; $done = $null
try {
  while ($t -lt $TimeoutSec -and -not $proc.HasExited) {
    Start-Sleep 2; $t += 2
    if (-not $done -and (Test-Path $log)) { $done = Select-String -Path $log -Pattern 'JourneyTest: DONE' -ErrorAction SilentlyContinue | Select-Object -First 1 }
    if ($done) { $proc.WaitForExit(30000) | Out-Null; break }   # it quits by itself; allow 30 s
  }
} finally { if (-not $proc.HasExited) { Stop-Process -Id $proc.Id -Force; $hung = $true } }
if (-not (Test-Path $log)) { Report 'run' $false 'no log file: the exe did not start'; "TEST FAILED. $OutDir"; exit 1 }

$all = @(Get-Content $log)
$steps = @($all | Where-Object { $_ -match 'JourneyTest: (PASS|FAIL) ' })
foreach ($l in $steps) { $m = [regex]::Match($l, 'JourneyTest: (PASS|FAIL) (.*)$'); Report $m.Groups[2].Value.Split(' ')[0] ($m.Groups[1].Value -eq 'PASS') $m.Groups[2].Value }
$d = $all | Where-Object { $_ -match 'JourneyTest: DONE (\d+)/(\d+)' } | Select-Object -First 1
if ($d) { $m = [regex]::Match($d, 'DONE (\d+)/(\d+)'); Report 'done' ($m.Groups[1].Value -eq $m.Groups[2].Value -and [int]$m.Groups[2].Value -gt 0) "DONE $($m.Groups[1].Value)/$($m.Groups[2].Value)" }
else { Report 'done' $false $(if ($hung) { "no DONE line after $TimeoutSec s: the game hung and was closed" } else { 'no DONE line: the game ended early (crash?)' }) }
$gym = @($all | Where-Object { $_ -match 'LoadMap.*Lvl_Gym|Lvl_Gym.*LoadMap' })
Report 'no-gym' ($gym.Count -eq 0) $(if ($gym) { $gym[0].Trim() } else { 'Lvl_Gym never loaded' })
$menu = @($all | Where-Object { $_ -match 'LoadMap.*Lvl_Menu' })
Report 'menu-start' ($menu.Count -ge 1) $(if ($menu) { 'started in Lvl_Menu' } else { 'no LoadMap Lvl_Menu line' })
$err = @($all | Where-Object { $_ -match 'Error:|Fatal error|Assertion failed|Ensure condition|Ensure failed' })
Report 'log' ($err.Count -eq 0) $(if ($err) { "$($err.Count) bad lines, first: " + $err[0].Trim() } else { '0 Error / ensure / assertion lines' })
if ($fail) { "TEST FAILED ($fail). Evidence: $OutDir"; exit 1 } else { "TEST OK. Evidence: $OutDir"; exit 0 }
