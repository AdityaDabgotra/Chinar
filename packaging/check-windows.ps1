# Exercise the actual installer and uninstaller only on a disposable CI runner.
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
if ($env:RUNNER_ENVIRONMENT -ne 'github-hosted') { throw 'Use a disposable hosted runner' }
$expected = .\build\chinar.exe --version
$msi = (Get-Item build/dist/*.msi).FullName
$target = Join-Path $env:LOCALAPPDATA 'Chinar'
if (Test-Path -LiteralPath $target) { throw 'Unexpected existing installation' }
$before = [Environment]::GetEnvironmentVariable('Path','User')
function Invoke-ChinarMsi([string]$action) {
  $process = Start-Process -FilePath msiexec.exe -WindowStyle Hidden -Wait -PassThru -ArgumentList "$action ""$msi"" /qn /norestart /L*v build\msi.log"
  if ($process.ExitCode -ne 0) {
    Select-String -Path build/msi.log -Pattern 'Return value 3|Error [0-9]+' -Context 5,1
    throw "Installer returned $($process.ExitCode)"
  }
}
function Test-ChinarBinary([string]$exe) {
  if ((& $exe --version) -ne $expected) { throw 'Version mismatch' }
  $sample = Join-Path (Split-Path -Parent $exe) 'examples\chai.chn'
  if ((& $exe $sample | Select-Object -Last 1) -ne 'Total: 45 rupees') { throw 'Example failed' }
}
Expand-Archive -Path build/dist/*.zip -DestinationPath 'build/portable test'
$node = (Get-Command node.exe).Source
Invoke-ChinarMsi '/i'
try {
  $userPath = [Environment]::GetEnvironmentVariable('Path','User')
  if ($target -notin ($userPath.Split(';') | ForEach-Object { $_.TrimEnd('\') })) { throw 'PATH entry missing' }
  $oldPath = $env:Path
  # Exclude the developer toolchain when testing both copies.
  $env:Path = "$env:SystemRoot\System32;$target"
  Test-ChinarBinary (Get-Command chinar.exe).Source
  Test-ChinarBinary (Resolve-Path 'build/portable test/chinar.exe').Path
  & $node test/cli.mjs "$target\chinar.exe"
} finally {
  if ($oldPath) { $env:Path = $oldPath }
  Invoke-ChinarMsi '/x'
}
if (Test-Path -LiteralPath "$target\chinar.exe") { throw 'CLI left behind' }
$after = [Environment]::GetEnvironmentVariable('Path','User')
# Windows Installer can normalize the final list delimiter. Compare the
# original ordered entries, including duplicate folders and interior gaps.
if (([string]$after).TrimEnd(';') -ne ([string]$before).TrimEnd(';')) {
  Write-Output "Entry counts: $(@(([string]$before).Split(';')).Count) before, $(@(([string]$after).Split(';')).Count) after"
  if ($after -like "*$target*") { throw 'Chinar PATH entry left behind' }
  throw 'PATH not restored'
}
Write-Output 'Windows install, clean PATH, portable and uninstall checks passed'
