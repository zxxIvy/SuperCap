$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

$scripts = @(
  "format_firmware.ps1",
  "audit_firmware_architecture.ps1",
  "check_firmware_syntax.ps1",
  "test_firmware_algorithms.ps1",
  "test_supercap_comm.ps1",
  "test_referee_system.ps1",
  "test_power_scheduler.ps1"
)

foreach ($script in $scripts) {
  $path = Join-Path $PSScriptRoot $script
  Write-Output "Running $script"
  if ($script -eq "format_firmware.ps1") {
    & $path -Check
  } else {
    & $path
  }
}

Write-Output "All firmware checks passed."
