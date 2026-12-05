$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot

$venvPython = Join-Path $PSScriptRoot '.venv\Scripts\python.exe'
$venvPythonw = Join-Path $PSScriptRoot '.venv\Scripts\pythonw.exe'
if (!(Test-Path $venvPython)) {
    $py = Get-Command py -ErrorAction SilentlyContinue
    $python = Get-Command python -ErrorAction SilentlyContinue
    if ($py) {
        & $py.Source -3 -m venv .venv
    } elseif ($python) {
        & $python.Source -m venv .venv
    } else {
        throw 'Python 3 not found. Install Python 3.10+ from https://www.python.org/downloads/'
    }
    & $venvPython -m pip install -r requirements.txt
}

if ($args -contains '--cli') {
    & $venvPython (Join-Path $PSScriptRoot 'ble_scanner.py') @args
} elseif (Test-Path $venvPythonw) {
    Start-Process -FilePath $venvPythonw -ArgumentList (@((Join-Path $PSScriptRoot 'ble_scanner.py')) + $args)
} else {
    & $venvPython (Join-Path $PSScriptRoot 'ble_scanner.py') @args
}
