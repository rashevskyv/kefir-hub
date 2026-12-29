# Runs the host test loop on a BC-250 board (no devkitPro needed).
#
#   powershell -ExecutionPolicy Bypass -File tools\dev\check.ps1         # tests/run.sh --quick
#   powershell -ExecutionPolicy Bypass -File tools\dev\check.ps1 -Full   # full tests/run.sh
param([switch]$Full)

Set-Location (Join-Path $PSScriptRoot '..\..')
if ($Full) { bcb tests/run.sh } else { bcb tests/run.sh --quick }
exit $LASTEXITCODE
