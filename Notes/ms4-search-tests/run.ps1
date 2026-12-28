# Runs one of MS4 Search's scripts in a windowless Unreal: takes the lock, runs, waits until the process is gone, releases the lock.
# Usage, from the real project: powershell -ExecutionPolicy Bypass -File Notes/ms4-search-tests/run.ps1 <script without .py> [options]
#   (nothing)      in the TEST COPY, inside the Editor, on Lvl_World. The scripts there are refreshed first
#   -Game          the game itself instead of the Editor (-game)
#   -Level <path>  another level, e.g. /Game/Maps/Lvl_Gym
#   -Real          in the REAL project: only when the Producer says so
#   -TimeoutSec n  about twice the time it should take
#   -Tag <text>    added to the result and log file names
# Result and log: nomads_v1/Saved/SearchTests/<script>.json and .log in the project it ran in (with -Game: <script>_game).
param([string]$Name, [switch]$Game, [switch]$Real, [string]$Level = '/Game/Maps/Lvl_World', [int]$TimeoutSec = 300, [string]$Tag = '')
$real_ = (Resolve-Path "$PSScriptRoot\..\..").Path
$root = if ($Real) { $real_ } else { "$real_-test" }
$locks = "$root\Notes\producer\locks"
if ((Test-Path "$locks\editor.lock") -or (Test-Path "$locks\build.lock")) { "BUSY: a lock is held in $root"; exit 2 }
if (@(Get-Process UnrealEditor, UnrealEditor-Cmd -ErrorAction SilentlyContinue).Count -ge 2) { "BUSY: two Editors are running"; exit 2 }
if (-not $Real) {
	python "$PSScriptRoot\..\qa-harness\sync_test_copy.py" tests
	if ($LASTEXITCODE -ne 0) { exit 2 }
	# Somebody may have taken the lock while the scripts were copied.
	if (Test-Path "$locks\editor.lock") { "BUSY: a lock is held in $root"; exit 2 }
}
$out = "$root\nomads_v1\Saved\SearchTests"
New-Item -ItemType Directory -Force $out | Out-Null
$base = if ($Game) { "$out\${Name}_game" } else { "$out\$Name" }
$base = "$base$Tag"   # two runs of one script side by side: own result and log each
if (Test-Path "$base.json") { Remove-Item "$base.json" -Force }
$since = (Get-Date).ToUniversalTime().ToString('yyyy-MM-ddTHH:mm:ssZ')
"{`"holder`": `"MS4 Search`", `"name`": `"MS4 Search`", `"since`": `"$since`", `"purpose`": `"$Name`"}" | Out-File -Encoding ascii "$locks\editor.lock"
try {
	$a = @("$root\nomads_v1\nomads_v1.uproject", $Level)
	if ($Game) { $a += '-game', '-EnablePython', '-windowed', '-ForceRes' }
	$a += "-ExecCmds=`"py $root\Notes\ms4-search-tests\$Name.py`"", '-RenderOffscreen', '-ResX=1280', '-ResY=720', '-unattended', '-nosplash', '-nosound', '-NoSteam', "-abslog=$base.log"
	$env:NOMADS_RESULT = "$base.json"
	$p = Start-Process "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList $a -PassThru -WindowStyle Hidden
	$id = $p.Id; $t = 0; $grace = 40
	while ($t -lt $TimeoutSec -and -not $p.HasExited -and $grace -gt 0) { Start-Sleep 1; $t++; if (Test-Path "$base.json") { $grace-- } }
	if (-not $p.HasExited) { Stop-Process -Id $id -Force -ErrorAction SilentlyContinue; "STOPPED after $t s" } else { "exited after ~$t s" }
	$p.Dispose(); $w = 0
	while ($w -lt 60 -and (Get-CimInstance Win32_Process -Filter "ProcessId=$id")) { Start-Sleep 1; $w++ }
} finally {
	Remove-Item "$locks\editor.lock" -Force
}
if (Test-Path "$base.json") { Get-Content "$base.json" } else { "NO result file" }
"--- errors in the log:"
Select-String "$base.log" -Pattern 'Error:|Ensure condition|LogNomads: Warning' | Select-Object -First 15 | ForEach-Object { $_.Line.Substring(0, [Math]::Min(260, $_.Line.Length)) }
