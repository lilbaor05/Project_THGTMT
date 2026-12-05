$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$outDir = Join-Path $root 'build\Windows'
$venvDir = Join-Path $PSScriptRoot '.venv-build'
$venvPy = Join-Path $venvDir 'Scripts\python.exe'

Set-Location $PSScriptRoot

if (!(Test-Path $venvPy)) {
    $py = Get-Command py -ErrorAction SilentlyContinue
    $python = Get-Command python -ErrorAction SilentlyContinue
    if ($py) {
        & $py.Source -3 -m venv $venvDir
    } elseif ($python) {
        & $python.Source -m venv $venvDir
    } else {
        throw 'Python 3 not found. Install Python 3.10+ from https://www.python.org/downloads/'
    }
}

& $venvPy -m pip install --upgrade pip
& $venvPy -m pip install bleak pyinstaller

New-Item -ItemType Directory -Force -Path $outDir | Out-Null

& $venvPy -m PyInstaller `
    --noconfirm --clean --onefile --windowed `
    --name BleScanner `
    --distpath $outDir `
    --workpath (Join-Path $PSScriptRoot 'build_tmp') `
    --specpath (Join-Path $PSScriptRoot 'build_tmp') `
    --paths $PSScriptRoot `
    --collect-all bleak `
    --collect-all winrt `
    --hidden-import gui_tk `
    --hidden-import backends `
    --hidden-import decoder `
    --exclude-module gi `
    --exclude-module dbus `
    ble_scanner.py

Remove-Item -Recurse -Force (Join-Path $PSScriptRoot 'build_tmp') -ErrorAction SilentlyContinue
Write-Host "Built: $(Join-Path $outDir 'BleScanner.exe')"
