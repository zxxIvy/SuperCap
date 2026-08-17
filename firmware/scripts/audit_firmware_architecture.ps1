$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

$workspaceRoot = Split-Path -Parent $PSScriptRoot
$userRoot = Join-Path $workspaceRoot "firmware\code -g474\USER"
$headers = Get-ChildItem -LiteralPath $userRoot -Filter "*.h"
$sources = Get-ChildItem -LiteralPath $userRoot -Filter "*.c"

$publicExterns = $headers | Select-String -CaseSensitive -Pattern '^\s*extern\s+.*;'
if ($publicExterns) {
  $publicExterns | ForEach-Object { Write-Error $_.Line }
  throw "Public USER headers must not export writable global state."
}

$publicData = $sources | Select-String -CaseSensitive -Pattern '^(?!static\b|typedef\b|#|//|/\*|const\b|CCMRAM\b)[A-Za-z_][^()]*;\s*$'
if ($publicData) {
  $publicData | ForEach-Object { Write-Error $_.Line }
  throw "USER source files must not define public file-scope data."
}

$pureModules = @("pid.c", "filter.c", "cap_com.c", "referee_system.c") |
  ForEach-Object { Join-Path $userRoot $_ }
$forbiddenIncludes = $pureModules | Select-String -CaseSensitive -Pattern '#include "(stm32g4xx_hal|main|app)\.h"'
if ($forbiddenIncludes) {
  $forbiddenIncludes | ForEach-Object { Write-Error $_.Line }
  throw "Pure logic modules must not depend on HAL, main, or App."
}

Write-Output "Firmware architecture audit passed."
