# Runs one of MS4 Behaviour's scripts in the test copy, in a windowless Editor: waits until the copy is free, refreshes it, takes the
# lock, runs, releases the lock. Run it from the real project, in the PowerShell tool:
#   & Notes/ms4-behaviour-tests/run.ps1 verify_t12 [-TimeoutSec 900] [-WaitSec 500]
# Result: Notes/ms4-behaviour-tests/<name>_result.json in the copy ("verify_" left out). Log: nomads_v1/Saved/Logs/ms4b_<name>.log there.
param([string]$Name, [int]$TimeoutSec = 900, [int]$WaitSec = 500)
$real = (Resolve-Path "$PSScriptRoot\..\..").Path
$copy = "$real-test"
$lock = "$copy\Notes\producer\locks\editor.lock"
$short = $Name -replace '^verify_', ''
$t = 0
while ($true) {
	# The copy already holds the latest build: only the scripts are refreshed, which also works while the real project is in use.
	$fresh = (Get-Item "$copy\TEST-COPY.txt").LastWriteTime -gt (Get-Item "$real\nomads_v1\Binaries\Win64\UnrealEditor-nomads_v1.dll").LastWriteTime
	$busy = (Test-Path $lock) -or (-not $fresh -and ((Test-Path "$real\Notes\producer\locks\build.lock") -or (Test-Path "$real\Notes\producer\locks\editor.lock"))) -or
		(@(Get-Process UnrealEditor, UnrealEditor-Cmd -ErrorAction SilentlyContinue).Count -ge 2)
	if (-not $busy) {
		$part = if ($fresh) { @('tests') } else { @() }
		$said = python "$real\Notes\qa-harness\sync_test_copy.py" @part
		if ($LASTEXITCODE -eq 0) {
			$since = (Get-Date).ToUniversalTime().ToString('yyyy-MM-ddTHH:mm:ssZ')
			$text = "{`"holder`": `"mcp:7ec63d55-e0fc-478e-aad7-80c28c149fc9`", `"name`": `"MS4 Behaviour`", `"since`": `"$since`", `"purpose`": `"$Name`"}"
			# -NoClobber fails when somebody was faster.
			try { $text | Out-File -Encoding ascii -NoClobber $lock -ErrorAction Stop; break } catch { }
		}
	}
	if ($t -ge $WaitSec) { "BUSY for $WaitSec s, nothing was run"; if (Test-Path $lock) { Get-Content $lock }; exit 2 }
	Start-Sleep 5; $t += 5
}
"waited $t s"; Get-Content "$copy\TEST-COPY.txt" | Select-Object -Skip 2 -First 1
$log = "$copy\nomads_v1\Saved\Logs\ms4b_$short.log"
$result = "$copy\Notes\ms4-behaviour-tests\${short}_result.json"
try {
	& "$copy\Notes\qa-harness\run_headless.ps1" -Script "$copy\Notes\ms4-behaviour-tests\$Name.py" -Result $result -Log $log -TimeoutSec $TimeoutSec
} finally {
	Remove-Item $lock -Force
}
