# Runs one MS4 World and zone test in the TEST COPY, headless, under its editor lock.
# Usage, from the real project: powershell -ExecutionPolicy Bypass -File Notes/ms4-world-tests/run.ps1 <script without .py> [-TimeoutSec n] [-Level path]
# Result and log: nomads_v1/Saved/Ms4World/<script>.json and .log in the test copy.
param([Parameter(Mandatory)][string]$Name, [string]$Level = '/Game/Maps/Lvl_World', [int]$TimeoutSec = 600, [switch]$Real)
$repo = (Resolve-Path "$PSScriptRoot\..\..").Path
# -Real: run in the real project instead (the tests save no asset). No sync then.
$root = if ($Real) { $repo } else { "$repo-test" }
$locks = "$root\Notes\producer\locks"
if ((Test-Path "$locks\editor.lock") -or (Test-Path "$locks\build.lock")) { "BUSY: a lock is held in $root"; exit 2 }
if (@(Get-Process UnrealEditor, UnrealEditor-Cmd -ErrorAction SilentlyContinue).Count -ge 2) { "BUSY: two Editors are running"; exit 2 }
if (-not $Real) {
	python "$PSScriptRoot\..\qa-harness\sync_test_copy.py" tests
	if ($LASTEXITCODE -ne 0) { exit 2 }
}
$out = "$root\nomads_v1\Saved\Ms4World"
New-Item -ItemType Directory -Force $out | Out-Null
if (Test-Path "$out\$Name.json") { Remove-Item "$out\$Name.json" -Force }
$since = (Get-Date).ToUniversalTime().ToString('yyyy-MM-ddTHH:mm:ssZ')
"{`"holder`": `"MS4 World and zone`", `"name`": `"MS4 World`", `"since`": `"$since`", `"purpose`": `"$Name`"}" | Out-File -Encoding ascii "$locks\editor.lock"
try {
	$env:NOMADS_RESULT = "$out\$Name.json"
	$args_ = @("$root\nomads_v1\nomads_v1.uproject", $Level, "-ExecCmds=`"py $root\Notes\ms4-world-tests\$Name.py`"",
		'-RenderOffscreen', '-ResX=1280', '-ResY=720', '-unattended', '-nosplash', '-nosound', '-NoSteam', "-abslog=$out\$Name.log")
	$p = Start-Process "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList $args_ -PassThru -WindowStyle Hidden
	$t = 0
	while ($t -lt $TimeoutSec -and -not $p.HasExited) {
		Start-Sleep 2; $t += 2
		# A script that fails while loading never quits the Editor: don't wait for the time limit.
		if ((Test-Path "$out\$Name.log") -and (Select-String -Path "$out\$Name.log" -Pattern 'LogPython: Error: Traceback' -Quiet)) { "SCRIPT FAILED to load"; break }
	}
	if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force; "STOPPED after $t s" } else { "exited after ~$t s" }
} finally {
	Remove-Item "$locks\editor.lock" -Force
}
if (Test-Path "$out\$Name.json") { Get-Content "$out\$Name.json" } else { "NO result file" }
