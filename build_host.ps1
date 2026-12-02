param([ValidateSet('Debug','Release')][string]$Configuration = 'Release')
$ErrorActionPreference = 'Stop'
$roots = @()
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (Test-Path $vswhere) {
    $roots += & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
}
foreach ($base in @("$env:ProgramFiles\Microsoft Visual Studio", "${env:ProgramFiles(x86)}\Microsoft Visual Studio")) {
    if (Test-Path $base) {
        $roots += Get-ChildItem $base -Directory -Recurse -ErrorAction SilentlyContinue |
            Where-Object { Test-Path (Join-Path $_.FullName 'MSBuild\Current\Bin\MSBuild.exe') } |
            ForEach-Object { $_.FullName }
    }
}
foreach ($root in ($roots | Select-Object -Unique)) {
    $msbuild = Join-Path $root 'MSBuild\Current\Bin\MSBuild.exe'
    $tools = Join-Path $root 'VC\Tools\MSVC'
    if (!(Test-Path $msbuild) -or !(Test-Path $tools)) { continue }
    $compiler = Get-ChildItem $tools -Directory | Sort-Object Name -Descending |
        Where-Object { Test-Path (Join-Path $_.FullName 'bin\Hostx64\x64\cl.exe') } | Select-Object -First 1
    if (!$compiler) { continue }
    # VS 2026 ships the v145 toolset; VS 2022 ships v143.
    $toolset = if ([version]$compiler.Name -ge [version]'14.50') { 'v145' } else { 'v143' }
    Write-Host "Building with $msbuild ($toolset)"
    & $msbuild (Join-Path $PSScriptRoot 'DoAn2026.sln') /m /nologo "/p:Configuration=$Configuration" /p:Platform=x64 "/p:PlatformToolset=$toolset"
    exit $LASTEXITCODE
}
$gcc = Get-Command gcc -ErrorAction SilentlyContinue
if ($gcc) {
    $outDir = Join-Path $PSScriptRoot "build\MinGW\$Configuration"
    New-Item -ItemType Directory -Force -Path $outDir | Out-Null
    $outExe = Join-Path $outDir 'DoAn2026.exe'
    $opt = if ($Configuration -eq 'Debug') { '-g -O0' } else { '-O2' }
    Write-Host "MSVC not found; building with $($gcc.Source) -> $outExe"
    & $gcc.Source -std=c11 -Wall -Wextra ($opt.Split(' ')) -DWIN32 -D_WINDOWS -D_WIN32_WINNT=0x0601 -D__USE_MINGW_ANSI_STDIO=1 `
        -I (Join-Path $PSScriptRoot 'common') -I (Join-Path $PSScriptRoot 'host') `
        (Join-Path $PSScriptRoot 'host\main.c') `
        (Join-Path $PSScriptRoot 'host\serial_win32.c') `
        (Join-Path $PSScriptRoot 'host\db_worker.c') `
        (Join-Path $PSScriptRoot 'common\protocol.c') `
        (Join-Path $PSScriptRoot 'common\sensor_math.c') `
        -mwindows -luser32 -lgdi32 -lcomctl32 -o $outExe
    exit $LASTEXITCODE
}
throw 'Neither MSVC x64 C++ build tools nor MinGW gcc were found.'
