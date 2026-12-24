# Plays nomads.JourneyTest (T27) without a cook: the game itself, windowless, from Lvl_Menu. Saves nothing. For the packaged .exe: Notes/build-tests/Test-Build.ps1.
# Usage: powershell -ExecutionPolicy Bypass -File Notes/world-tests/run_journey.ps1 [-Real] [-TimeoutSec 600]     (-Real: in the real project, else the test copy)
# Log: nomads_v1/Saved/WorldTests/journey_test.log. Pictures: nomads_v1/Saved/Screenshots/**/JourneyTest_<n>_<step>.png
param([switch]$Real, [int]$TimeoutSec = 600)
$real_ = (Resolve-Path "$PSScriptRoot\..\..").Path
$root = if ($Real) { $real_ } else { "$real_-test" }
$locks = "$root\Notes\producer\locks"
if ((Test-Path "$locks\editor.lock") -or (Test-Path "$locks\build.lock")) { "BUSY: a lock is held in $root"; exit 2 }
if (@(Get-Process UnrealEditor, UnrealEditor-Cmd -ErrorAction SilentlyContinue).Count -ge 2) { "BUSY: two Editors are running"; exit 2 }
$out = "$root\nomads_v1\Saved\WorldTests"; $log = "$out\journey_test.log"
New-Item -ItemType Directory -Force $out | Out-Null
if (Test-Path $log) { Remove-Item $log -Force }
$started = Get-Date
"{`"holder`": `"MS3 D World maps`", `"name`": `"MS3 D World maps`", `"since`": `"$($started.ToUniversalTime().ToString('yyyy-MM-ddTHH:mm:ssZ'))`", `"purpose`": `"nomads.JourneyTest`"}" | Out-File -Encoding ascii "$locks\editor.lock"
try {
	$a = "$root\nomads_v1\nomads_v1.uproject", '/Game/Maps/Lvl_Menu', '-game', '-windowed', '-ForceRes', '-ResX=1280', '-ResY=720', '-ExecCmds="nomads.JourneyTest"',
		'-RenderOffscreen', '-unattended', '-nosplash', '-nosound', '-NoSteam', "-abslog=$log"
	$p = Start-Process "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList $a -PassThru -WindowStyle Hidden
	$id = $p.Id
	if ($p.WaitForExit($TimeoutSec * 1000)) { "exited by itself after $([int]((Get-Date) - $started).TotalSeconds) s" } else { Stop-Process -Id $id -Force; "STOPPED after $TimeoutSec s" }
	$w = 0
	while ($w -lt 60 -and (Get-CimInstance Win32_Process -Filter "ProcessId=$id")) { Start-Sleep 1; $w++ }
} finally {
	Remove-Item "$locks\editor.lock" -Force
}
Select-String $log -Pattern 'JourneyTest:' | ForEach-Object { $_.Line }
"--- errors in the log:"
Select-String $log -Pattern 'Error:|Ensure condition|LogNomads: Warning' | Select-Object -First 15 | ForEach-Object { $_.Line.Substring(0, [Math]::Min(260, $_.Line.Length)) }
"--- pictures:"
Get-ChildItem "$root\nomads_v1\Saved\Screenshots" -Recurse -Filter 'JourneyTest_*.png' | Where-Object { $_.LastWriteTime -ge $started } | ForEach-Object { $_.FullName }
