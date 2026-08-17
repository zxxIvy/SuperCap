$ErrorActionPreference = "Continue"
Set-StrictMode -Version Latest

$workspaceRoot = Split-Path -Parent $PSScriptRoot
$firmwareRoot = Join-Path $workspaceRoot "firmware\code -g474"
$userRoot = Join-Path $firmwareRoot "USER"
$compiler = Get-Command arm-none-eabi-gcc -ErrorAction Stop

$includeDirectories = @(
  "Core\Inc",
  "Drivers\STM32G4xx_HAL_Driver\Inc",
  "Drivers\STM32G4xx_HAL_Driver\Inc\Legacy",
  "Drivers\CMSIS\Device\ST\STM32G4xx\Include",
  "Drivers\CMSIS\Include",
  "Drivers\CMSIS\DSP\Include",
  "USER"
)

$commonArguments = @(
  "-mcpu=cortex-m4",
  "-mfpu=fpv4-sp-d16",
  "-mfloat-abi=hard",
  "-mthumb",
  "-std=c11",
  "-fsyntax-only",
  "-DUSE_HAL_DRIVER",
  "-DSTM32G474xx",
  "-DARM_MATH_CM4"
)

foreach ($directory in $includeDirectories) {
  $commonArguments += "-I$(Join-Path $firmwareRoot $directory)"
}

$sourceFiles = @(Get-ChildItem -LiteralPath $userRoot -File -Filter "*.c" |
  Sort-Object FullName |
  Select-Object -ExpandProperty FullName)
$sourceFiles += Join-Path $firmwareRoot "Core\Src\main.c"
$sourceFiles += Join-Path $firmwareRoot "Core\Src\stm32g4xx_it.c"

$failedFiles = @()
foreach ($sourceFile in $sourceFiles) {
  Write-Output "Checking $([IO.Path]::GetFileName($sourceFile))"
  & $compiler.Source @commonArguments $sourceFile
  if ($LASTEXITCODE -ne 0) {
    $failedFiles += $sourceFile
  }
}

if ($failedFiles.Count -ne 0) {
  Write-Error "ARM syntax check failed for $($failedFiles.Count) file(s)."
  foreach ($failedFile in $failedFiles) {
    Write-Error "  $failedFile"
  }
  exit 1
}

Write-Output "ARM syntax check passed for $($sourceFiles.Count) owned source files."
