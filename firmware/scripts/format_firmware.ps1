param(
  [switch]$Check
)

$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

$workspaceRoot = Split-Path -Parent $PSScriptRoot
$firmwareRoot = Join-Path $workspaceRoot "firmware\code -g474"
$userRoot = Join-Path $firmwareRoot "USER"

$clangFormat = Get-Command clang-format -ErrorAction Stop
$sourceFiles = Get-ChildItem -LiteralPath $userRoot -File |
  Where-Object { $_.Extension -in ".c", ".h" } |
  Sort-Object FullName |
  Select-Object -ExpandProperty FullName

if ($sourceFiles.Count -eq 0) {
  throw "No firmware source files found under $userRoot"
}

if ($Check) {
  foreach ($sourceFile in $sourceFiles) {
    & $clangFormat.Source --dry-run --Werror $sourceFile
    if ($LASTEXITCODE -ne 0) {
      throw "Firmware formatting check failed for $sourceFile. Run scripts/format_firmware.ps1 to fix it."
    }
  }
  Write-Output "Formatting check passed for $($sourceFiles.Count) USER files."
  exit 0
}

foreach ($sourceFile in $sourceFiles) {
  & $clangFormat.Source -i $sourceFile
  if ($LASTEXITCODE -ne 0) {
    throw "clang-format failed for $sourceFile with exit code $LASTEXITCODE"
  }
}

Write-Output "Formatted $($sourceFiles.Count) USER files."
