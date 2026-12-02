# Windows / VS 2022 runner for the real openFrameworks build.
# Builds nothing: run it after "Build Solution" on each project (or a batch build). For every manifest line it runs the
# example's exe with --frames 90 --keys ... --capture, collects bin\data\<name>.png into tests\captures\, then compares.
#   powershell -ExecutionPolicy Bypass -File tools\capture_all.ps1            # compare with tests\baseline
#   powershell -ExecutionPolicy Bypass -File tools\capture_all.ps1 -Accept    # (re)write the baselines
param([switch]$Accept, [string]$Config = "Release")
$root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
Set-Location $root
New-Item -ItemType Directory -Force -Path tests\captures | Out-Null
$fails = 0
Get-Content tools\manifest.txt | ForEach-Object {
    $line = $_.Trim(); if ($line -eq "" -or $line.StartsWith("#")) { return }
    $parts = $line.Split("|") | ForEach-Object { $_.Trim() }
    $name = $parts[0]; $keys = $parts[1]
    $exe = Join-Path $root "$name\bin\$name.exe"
    if ($Config -eq "Debug") { $exe = Join-Path $root "$name\bin\$name`_debug.exe" }
    if (-not (Test-Path $exe)) { Write-Host "SKIP $name (no exe at $exe)"; return }
    $png = "$name.png"
    & $exe --frames 90 --keys $keys --capture $png
    if ($LASTEXITCODE -ne 0) { Write-Host "FAIL (run) $name exit $LASTEXITCODE"; $fails++ ; return }
    $src = Join-Path $root "$name\bin\data\$png"
    if (Test-Path $src) { Copy-Item $src (Join-Path $root "tests\captures\$png") -Force; Write-Host "captured $name" }
    else { Write-Host "FAIL (no capture) $name"; $fails++ }
}
$acceptFlag = if ($Accept) { "--accept" } else { "" }
python tools\compare_frames.py tests\captures tests\baseline $acceptFlag
exit ($fails + $LASTEXITCODE)
