# Runs one MS4 art script in the REAL project, headless, under editor.lock. -Mode is passed to the script as NOMADS_MODE.
# Result: Notes/ms4-art-tests/<result>.json. Log: nomads_v1/Saved/Logs/ms4art_<name>_<mode>.log
param([Parameter(Mandatory)][string]$Name, [string]$Mode = 'read', [string]$Result = '', [int]$TimeoutSec = 600)
$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$locks = "$root\Notes\producer\locks"
if ((Test-Path "$locks\editor.lock") -or (Test-Path "$locks\build.lock")) { "BUSY: a lock is held"; exit 2 }
if (@(Get-Process UnrealEditor, UnrealEditor-Cmd -ErrorAction SilentlyContinue).Count -ge 2) { "BUSY: two Editors are running"; exit 2 }
if (-not $Result) { $Result = "${Name}_result" }
$since = (Get-Date).ToUniversalTime().ToString('yyyy-MM-ddTHH:mm:ssZ')
"{`"holder`": `"art binding sub-agent`", `"name`": `"MS4 art`", `"since`": `"$since`", `"purpose`": `"$Name $Mode`"}" | Out-File -Encoding ascii -NoClobber "$locks\editor.lock" -ErrorAction Stop
try {
	$env:NOMADS_MODE = $Mode
	& "$root\Notes\qa-harness\run_headless.ps1" -Script "$PSScriptRoot\$Name.py" -Result "$PSScriptRoot\$Result.json" -Log "$root\nomads_v1\Saved\Logs\ms4art_${Name}_$Mode.log" -TimeoutSec $TimeoutSec
} finally {
	Remove-Item "$locks\editor.lock" -Force
}
