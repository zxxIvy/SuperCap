$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

$workspaceRoot = Split-Path -Parent $PSScriptRoot
$userRoot = Join-Path $workspaceRoot "firmware\code -g474\USER"
$testSource = Join-Path $workspaceRoot "tests\power_scheduler_test.c"
$testBinary = Join-Path ([IO.Path]::GetTempPath()) "supercap_power_scheduler_test.exe"
$compiler = Get-Command gcc -ErrorAction Stop
$compilerArguments = @(
  "-std=c11",
  "-Wall",
  "-Wextra",
  "-Werror",
  "-I$userRoot",
  $testSource,
  (Join-Path $userRoot "tim_task.c"),
  "-o",
  $testBinary
)

& $compiler.Source @compilerArguments
if ($LASTEXITCODE -ne 0) {
  throw "Host test compilation failed with exit code $LASTEXITCODE"
}

& $testBinary
if ($LASTEXITCODE -ne 0) {
  throw "Power scheduler tests failed with exit code $LASTEXITCODE"
}
