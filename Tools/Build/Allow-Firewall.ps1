<#
  Allows one packaged Nomads exe through Windows Firewall (stops the "Windows Security Alert" prompt at first launch).
  NOT run automatically: it needs administrator rights, so Windows shows a UAC prompt on the user's screen.

    powershell -ExecutionPolicy Bypass -File Tools\Build\Allow-Firewall.ps1                 # newest build in F:\UnrealProjects\NomadsBuilds
    powershell -ExecutionPolicy Bypass -File Tools\Build\Allow-Firewall.ps1 -Exe "F:\UnrealProjects\NomadsBuilds\002_xxx\Windows\nomads_v1\Binaries\Win64\nomads_v1.exe"

  A firewall rule matches ONE exact exe path, so each new build folder needs its own rule (run this once per build).
  Remove old rules:  Get-NetFirewallRule -DisplayName 'Nomads build *' | Remove-NetFirewallRule   (admin)
#>
param([string]$Exe, [string]$OutRoot = 'F:\UnrealProjects\NomadsBuilds')

if (-not $Exe) {
  $Exe = Get-ChildItem $OutRoot -Recurse -Filter 'nomads_v1.exe' | Where-Object FullName -like '*Binaries\Win64*' |
         Sort-Object LastWriteTime -Descending | Select-Object -First 1 -ExpandProperty FullName
}
if (-not $Exe -or -not (Test-Path $Exe)) { Write-Output "No exe found: $Exe"; exit 1 }

$isAdmin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $isAdmin) {
  # Re-launch this script elevated (UAC prompt), pass the exe path on.
  Start-Process powershell -Verb RunAs -Wait -ArgumentList '-NoProfile','-ExecutionPolicy','Bypass','-File',"`"$PSCommandPath`"",'-Exe',"`"$Exe`""
  exit
}

$rel  = $Exe.Substring($OutRoot.TrimEnd('\').Length + 1)          # 001_xxx\Windows\nomads_v1\Binaries\Win64\nomads_v1.exe
$name = 'Nomads build ' + ($rel -split '\\')[0]                     # e.g. "Nomads build 001_f597c8e+wip_Development"
Get-NetFirewallRule -DisplayName $name -ErrorAction SilentlyContinue | Remove-NetFirewallRule
New-NetFirewallRule -DisplayName $name -Direction Inbound -Program $Exe -Action Allow -Profile Any | Out-Null
"Allowed: $Exe  (rule '$name')"
