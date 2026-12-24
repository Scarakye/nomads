<#
  Nomads packaged build (Win64). One command:
    powershell -ExecutionPolicy Bypass -File Tools\Build\Make-Build.ps1            # Development build
    powershell -ExecutionPolicy Bypass -File Tools\Build\Make-Build.ps1 -Config Shipping

  Output (outside the repo):  F:\UnrealProjects\NomadsBuilds\<N>_<commit>_<Config>\Windows\nomads_v1.exe
  Log:                        F:\UnrealProjects\NomadsBuilds\logs\<N>_<commit>_<Config>.log
  Needs the Unreal Editor CLOSED (the cook rebuilds Editor binaries and uses the same files).
  See Notes/build-manager.md.
#>
param(
  [ValidateSet('Development','Shipping')][string]$Config = 'Development',
  [string]$Engine  = 'C:\Program Files\Epic Games\UE_5.9',
  [string]$OutRoot = 'F:\UnrealProjects\NomadsBuilds',
  # MS3 T27: three maps. Lvl_Menu is the start map (GameDefaultMap in DefaultEngine.ini); -map only says what to COOK, it never picks the start map.
  [string]$Map     = '/Game/Maps/Lvl_Menu+/Game/Maps/Lvl_World+/Game/Maps/Lvl_Gym',
  [switch]$SkipEditorBuild,   # only if Editor binaries are already current
  [switch]$SkipCompileCheck,  # skip the fast Game-target compile check
  [switch]$CheckOnly,         # run only the compile check, then stop (no cook)
  [switch]$NoTest,            # skip the exe test (Notes/build-tests/Test-Build.ps1) after a good package
  [switch]$NoFirewall         # never show the firewall UAC prompt (also skipped when Notes\producer\locks\away.flag exists)
)
$ErrorActionPreference = 'Stop'
$repo    = Split-Path (Split-Path $PSScriptRoot)          # ...\Nomads
$project = Join-Path $repo 'nomads_v1\nomads_v1.uproject'
$uat     = Join-Path $Engine 'Engine\Build\BatchFiles\RunUAT.bat'

# Only an Editor on THIS folder blocks the build; an Editor on the test copy (Nomads-test) may stay open.
$mine = Get-CimInstance Win32_Process -Filter "Name like 'UnrealEditor%'" -ErrorAction SilentlyContinue |
        Where-Object { $_.CommandLine -like "*$repo\nomads_v1\*" }
if ($mine) { Write-Output 'STOP: an Editor is running on the real project. Close it first (save everything).'; exit 2 }
$locks = Join-Path $repo 'Notes\producer\locks'
if (Test-Path "$locks\editor.lock") { Write-Output 'STOP: editor.lock is held (someone uses the Editor slot). Wait for the Producer.'; exit 2 }
if (Test-Path "$locks\build.lock")  { Write-Output 'STOP: build.lock is held (another build).'; exit 2 }
New-Item -ItemType Directory -Force $OutRoot, "$OutRoot\logs" | Out-Null

# Build number = highest existing number + 1
$last = Get-ChildItem $OutRoot -Directory | Where-Object Name -match '^(\d+)_' |
        ForEach-Object { [int]($_.Name -split '_')[0] } | Sort-Object -Descending | Select-Object -First 1
$n      = if ($last) { $last + 1 } else { 1 }
$commit = (git -C $repo rev-parse --short HEAD).Trim()
$dirty  = if (git -C $repo status --porcelain -- nomads_v1/Source nomads_v1/Config) { '+wip' } else { '' }
$name   = '{0:D3}_{1}{2}_{3}' -f $n, $commit, $dirty, $Config
$out    = Join-Path $OutRoot $name
$log    = Join-Path $OutRoot "logs\$name.log"

$uatArgs = @('BuildCookRun',"-project=$project",'-noP4','-platform=Win64',
  "-clientconfig=$Config",'-build','-cook',"-map=$Map",'-stage','-pak','-compressed',
  '-prereqs','-archive',"-archivedirectory=$out",'-utf8output','-unattended','-nosplash',
  # Loaded by NAME in C++ (StaticLoadObject / LoadObject), so no map or Blueprint points at them: the cook would miss them. See Notes/build-manager.md "Cook gaps".
  "-cookdir=$($repo -replace '\\','/')/nomads_v1/Content/Nomads/LookDev+$($repo -replace '\\','/')/nomads_v1/Content/Nomads/Discovery")
if ($SkipEditorBuild) { $uatArgs += '-skipbuildeditor' }

# --- Step 1: fast Game-target compile check (UHT + compile, no cook). Catches Editor-only code in the runtime module
#     (e.g. UCLASS parents from Editor modules, Editor-only engine calls) in ~1 min instead of after the long cook.
# build.lock for the compile check + cook (same format as the other locks). Always released in 'finally', also after a failure or exit.
# Not held during the exe test: the test only runs the packaged game.
$lockFile = "$locks\build.lock"
$since = (Get-Date).ToUniversalTime().ToString('yyyy-MM-ddTHH:mm:ssZ')
"{`"holder`":`"Build Manager`",`"since`":`"$since`",`"purpose`":`"build $name`"}" | Out-File -Encoding ascii $lockFile
$sw = [Diagnostics.Stopwatch]::StartNew()
try {
if (-not $SkipCompileCheck) {
  $chk = Join-Path $OutRoot "logs\$name.compile-check.log"
  & (Join-Path $Engine 'Engine\Build\BatchFiles\Build.bat') nomads_v1 Win64 $Config "-Project=$project" -WaitMutex -FromMsBuild *> $chk
  if ($LASTEXITCODE -ne 0) {
    'COMPILE CHECK FAILED (Game target). First errors:'
    Select-String -Path $chk -Encoding unicode -Pattern 'error C\d+|: error |Error: ' | Select-Object -First 15 | ForEach-Object { $_.Line.Trim() }
    'LOG    ' + $chk; exit 3
  }
  'Compile check OK ({0:mm\:ss})' -f $sw.Elapsed
  if ($CheckOnly) { exit 0 }
}
& $uat @uatArgs *> $log
$code = $LASTEXITCODE
} finally { Remove-Item $lockFile -Force -ErrorAction SilentlyContinue }
$sw.Stop()

Select-String -Path $log -Encoding unicode -Pattern 'error C\d+|: error |Error: |BUILD SUCCESSFUL|BUILD FAILED|AutomationTool exiting' |
  Select-Object -Last 25 | ForEach-Object { $_.Line.Trim() }
$exe = Get-ChildItem $out -Recurse -Filter 'nomads_v1.exe' -ErrorAction SilentlyContinue | Select-Object -First 1

# --- Step 3: publish to the STABLE folder "Latest" + firewall rule (one rule for a fixed path = one UAC prompt ever) ---
# Windows firewall rules match an exact exe path, so a new numbered folder would prompt again. We mirror every good build
# to F:\UnrealProjects\NomadsBuilds\Latest\ (the numbered folder stays as history) and allow only that exe.
$fw = ''
if ($code -eq 0 -and $exe) {
  $latest = Join-Path $OutRoot 'Latest'
  robocopy $out $latest /MIR /NFL /NDL /NJH /NJS /NP /R:1 /W:1 | Out-Null
  if ($LASTEXITCODE -ge 8) { $fw = "Latest NOT updated (files in use? close the game running from Latest). Build is in $out" }
  else {
    $latestExe = Join-Path $latest 'Windows\nomads_v1\Binaries\Win64\nomads_v1.exe'
    $ruleOk = (netsh advfirewall firewall show rule name='Nomads build Latest' 2>$null | Select-String -SimpleMatch $latestExe)
    $away = Test-Path (Join-Path $repo 'Notes\producer\locks\away.flag')
    if ($ruleOk) { $fw = 'firewall rule: OK (Latest)' }
    elseif ($NoFirewall -or $away) { $fw = "firewall rule pending: run  powershell -File Tools\Build\Allow-Firewall.ps1 -Exe `"$latestExe`"  (UAC prompt, needs the user)" }
    else {
      $p = Start-Process powershell -PassThru -WindowStyle Hidden -ArgumentList '-NoProfile','-ExecutionPolicy','Bypass','-File',(Join-Path $PSScriptRoot 'Allow-Firewall.ps1'),'-Exe',"`"$latestExe`""
      if ($p.WaitForExit(90000)) { $fw = 'firewall rule: created (Latest)' }
      else { try { $p.Kill() } catch {}; $fw = "firewall rule pending: UAC not answered in 90 s; run  powershell -File Tools\Build\Allow-Firewall.ps1 -Exe `"$latestExe`"" }
    }
  }
}
# --- Cook check: the three maps and the assets that C++ loads by name must be in the cooked output ---
$missing = @()
if ($code -eq 0) {
  # IoStore packs the cooked files into a container; its table of contents (.utoc) lists every package name in plain text.
  $toc = Get-ChildItem $out -Recurse -Filter 'nomads_v1-Windows.utoc' | Select-Object -First 1
  $bytes = [Text.Encoding]::GetEncoding(28591).GetString([IO.File]::ReadAllBytes($toc.FullName))
  $must = 'Lvl_Menu','Lvl_World','Lvl_Gym','MI_NomadInk','MI_ResourceHighlight','M_FogOfWar','DA_NomadBipedLookup','DA_NomadsWorld','DA_NomadGenetics','SM_Campfire_Medium','MPC_FireTrial'
  $missing = $must | Where-Object { -not $bytes.Contains($_) }
  if ($missing) { 'COOK CHECK FAILED, not in the cooked output: ' + ($missing -join ', '); $code = 4 } else { 'Cook check OK (3 maps + by-name assets)' }
}
$size = if (Test-Path $out) { [math]::Round((Get-ChildItem $out -Recurse -File | Measure-Object Length -Sum).Sum/1MB) } else { 0 }
'RESULT exit={0} time={1:mm\:ss} size={2}MB exe={3}' -f $code, $sw.Elapsed, $size, $exe.FullName
'LOG    ' + $log
if ($fw) { 'LATEST ' + (Join-Path $OutRoot 'Latest\Windows\nomads_v1.exe') ; $fw }

# --- Step 4: play-test the exe from Latest (menu -> Start Journey -> travel -> game over). Runs off-screen, no clicking. ---
$test = Join-Path $repo 'Notes\build-tests\Test-Build.ps1'
if ($code -eq 0 -and -not $NoTest -and (Test-Path $test)) {
  & powershell -NoProfile -ExecutionPolicy Bypass -File $test -Exe (Join-Path $OutRoot 'Latest\Windows\nomads_v1.exe') -OutDir (Join-Path $OutRoot "logs\$name.test")
  if ($LASTEXITCODE -ne 0) { $code = 5 }
}
exit $code
