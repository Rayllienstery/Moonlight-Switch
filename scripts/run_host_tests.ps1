# Host unit tests (no Switch / Docker). Exit 0 on success.
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$Include = Join-Path $Root 'app\include'
$Src = Join-Path $Root 'tests\mouse_mode_input_policy_test.cpp'
$OutDir = Join-Path $Root 'build\host-tests'
$Out = Join-Path $OutDir 'mouse_mode_input_policy_test.exe'

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

function Find-Cl {
    if (Get-Command cl -ErrorAction SilentlyContinue) {
        return (Get-Command cl).Source
    }
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path $vswhere) {
        $install = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if ($install) {
            $tools = Get-ChildItem -Path (Join-Path $install 'VC\Tools\MSVC') -Directory -ErrorAction SilentlyContinue |
                Sort-Object Name -Descending |
                Select-Object -First 1
            if ($tools) {
                $cl = Join-Path $tools.FullName 'bin\Hostx64\x64\cl.exe'
                if (Test-Path $cl) { return $cl }
            }
        }
    }
    return $null
}

# Prefer Docker gcc when no host toolchain is on PATH — same machine builds NRO that way.
$compiler = $null
$mode = $null
if (Get-Command clang++ -ErrorAction SilentlyContinue) {
    $compiler = 'clang++'; $mode = 'host'
} elseif (Get-Command g++ -ErrorAction SilentlyContinue) {
    $compiler = 'g++'; $mode = 'host'
} else {
    $cl = Find-Cl
    if ($cl) {
        $compiler = $cl; $mode = 'msvc'
    } elseif (Get-Command docker.exe -ErrorAction SilentlyContinue) {
        $mode = 'docker'
    }
}

if (-not $mode) {
    Write-Error 'No C++ compiler found (clang++, g++, cl, or docker).'
}

if ($mode -eq 'docker') {
    Write-Host 'Compiling host tests in docker (gcc:bookworm) ...'
    $repoUnix = ($Root -replace '\\', '/')
    if ($repoUnix -match '^[A-Za-z]:') {
        $repoUnix = '/' + $repoUnix.Substring(0, 1).ToLower() + $repoUnix.Substring(2)
    }
    & docker.exe run --rm -v "${Root}:/src" -w /src gcc:bookworm bash -lc @'
set -euo pipefail
mkdir -p build/host-tests
g++ -std=c++17 -Wall -Wextra -I app/include tests/mouse_mode_input_policy_test.cpp -o build/host-tests/mouse_mode_input_policy_test
./build/host-tests/mouse_mode_input_policy_test
'@
    exit $LASTEXITCODE
}

Write-Host "Compiling with $compiler ..."
if ($mode -eq 'msvc') {
    $msvcBin = Split-Path $compiler
    $env:Path = "$msvcBin;" + $env:Path
    # cl needs vcvars for link.exe / libs — invoke through VsDevCmd when possible
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $install = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $vsDev = Join-Path $install 'Common7\Tools\VsDevCmd.bat'
    $cmd = "`"$vsDev`" -arch=amd64 -host_arch=amd64 >nul && cl /nologo /EHsc /std:c++17 /I`"$Include`" `"$Src`" /Fe`"$Out`" && `"$Out`""
    cmd.exe /c $cmd
    exit $LASTEXITCODE
}

& $compiler -std=c++17 -Wall -Wextra -I $Include $Src -o $Out
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
Write-Host "Running $Out ..."
& $Out
exit $LASTEXITCODE
