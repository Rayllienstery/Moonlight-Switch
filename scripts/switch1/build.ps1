<#
.SYNOPSIS
  One-shot Switch 1 NRO build via Docker (devkitpro/devkita64).

.DESCRIPTION
  No local MSYS/devkitPro needed. Requires Docker Desktop running.
  Output:
    build\switch\Moonlight.nro
    build\switch\Moonlight-Switch.nro
    build\switch\Moon-Stock.nro

.EXAMPLE
  .\scripts\switch1\build.ps1
  .\scripts\switch1\build.ps1 -Clean
  .\scripts\switch1\build.ps1 -CopyToDesktop
  .\scripts\switch1\build.ps1 -CopyToDesktop -DeployMtp
#>
[CmdletBinding()]
param(
    [string]$Image = 'devkitpro/devkita64:latest',
    [string]$BuildDir = 'build/switch',
    [switch]$Clean,
    [switch]$CopyToDesktop,
    # Silent DBI MTP push to Homebrew/Moon-Stock (no Explorer confirm dialogs).
    [switch]$DeployMtp,
    [switch]$Pull
)

$ErrorActionPreference = 'Stop'
$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$InnerScript = Join-Path $PSScriptRoot 'build-in-docker.sh'

if (-not (Test-Path -LiteralPath $InnerScript)) {
    throw "Missing $InnerScript"
}

$docker = Get-Command docker.exe -ErrorAction SilentlyContinue
if (-not $docker) {
    throw 'docker.exe not found. Install/start Docker Desktop.'
}

Push-Location -LiteralPath $RepoRoot
try {
    if ($Pull) {
        & docker.exe pull $Image
        if ($LASTEXITCODE -ne 0) { throw "docker pull failed: $LASTEXITCODE" }
    }

    if ($Clean -and (Test-Path -LiteralPath (Join-Path $RepoRoot ($BuildDir -replace '/', '\')))) {
        Remove-Item -LiteralPath (Join-Path $RepoRoot ($BuildDir -replace '/', '\')) -Recurse -Force
        Write-Host "Removed $BuildDir"
    }

    # Git Bash / WSL not required: feed the script over stdin.
    $bash = Get-Content -LiteralPath $InnerScript -Raw -Encoding UTF8
    if ($bash.Length -gt 0 -and [int][char]$bash[0] -eq 0xFEFF) {
        $bash = $bash.Substring(1)
    }
    # Normalize CRLF / stray CR for bash -s
    $bash = $bash -replace "`r`n", "`n" -replace "`r", "`n"
    if (-not $bash.EndsWith("`n")) { $bash += "`n" }

    Write-Host "Building Switch 1 NRO with $Image ..."
    Write-Host "Repo: $RepoRoot"
    Write-Host "Out : $BuildDir\Moonlight.nro (+ Moon-Stock.nro / Moonlight-Switch.nro)"

    $env:BUILD_DIR = $BuildDir
    $jobs = [Environment]::ProcessorCount
    if ($jobs -lt 1) { $jobs = 4 }

    # Write LF script next to the repo mount so Docker can bash it without a
    # PowerShell pipe (pipes reintroduce CR and break the trailing sha256sum).
    $tmpShHost = Join-Path $RepoRoot ('.tmp-switch1-build-' + [guid]::NewGuid().ToString('n') + '.sh')
    $tmpShDocker = '/' + ((Split-Path -Leaf $tmpShHost) -replace '\\', '/')
    # Docker mount is repo root at /src
    $tmpShDocker = '/src/' + (Split-Path -Leaf $tmpShHost)
    try {
        [System.IO.File]::WriteAllText($tmpShHost, $bash, (New-Object System.Text.UTF8Encoding $false))
        & docker.exe run --rm `
            -v "${RepoRoot}:/src" `
            -w /src `
            -e "DEVKITPRO=/opt/devkitpro" `
            -e "BUILD_DIR=$BuildDir" `
            -e "JOBS=$jobs" `
            $Image `
            bash $tmpShDocker
        $dockerExit = $LASTEXITCODE
    } finally {
        Remove-Item -LiteralPath $tmpShHost -Force -ErrorAction SilentlyContinue
    }

    $nro = Join-Path $RepoRoot (($BuildDir -replace '/', '\') + '\Moonlight.nro')
    $stock = Join-Path $RepoRoot (($BuildDir -replace '/', '\') + '\Moon-Stock.nro')
    if (-not (Test-Path -LiteralPath $nro)) {
        throw "Docker build failed with exit $dockerExit (NRO missing: $nro)"
    }
    if ($dockerExit -ne 0) {
        Write-Warning "Docker exited $dockerExit but NRO exists; continuing."
    }

    $hash = (Get-FileHash -LiteralPath $nro -Algorithm SHA256).Hash
    $size = (Get-Item -LiteralPath $nro).Length
    Write-Host ""
    Write-Host "OK  $nro"
    Write-Host "    $([math]::Round($size/1MB, 2)) MB"
    Write-Host "    SHA256 $hash"
    if (Test-Path -LiteralPath $stock) {
        Write-Host "OK  $stock"
    }

    if ($CopyToDesktop) {
        $desk = [Environment]::GetFolderPath('Desktop')
        Copy-Item -LiteralPath $stock -Destination (Join-Path $desk 'Moon-Stock.nro') -Force
        Write-Host "Copied to Desktop\Moon-Stock.nro"
    }

    if ($DeployMtp) {
        $deploy = Join-Path $PSScriptRoot 'deploy-mtp.ps1'
        $payload = if (Test-Path -LiteralPath $stock) { $stock } else { $nro }
        Write-Host ""
        Write-Host "Deploying via DBI MTP ..."
        try {
            & $deploy -NroPath $payload
        } catch {
            Write-Warning "MTP deploy skipped/failed: $($_.Exception.Message)"
        }
    }
}
finally {
    Pop-Location
}
