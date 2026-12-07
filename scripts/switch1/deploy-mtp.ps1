<#
.SYNOPSIS
  Silent MTP deploy of Moon-Stock.nro to DBI (Switch Homebrew).

.DESCRIPTION
  Avoids Explorer/DBI confirmation dialogs:
  - never InvokeVerb('delete')
  - never overwrite in place
  - park the old file off-device with MoveHere, then CopyHere the new name

  Target: Switch / Homebrew / Moon-Stock / Moon-Stock.nro

.EXAMPLE
  .\scripts\switch1\deploy-mtp.ps1
  .\scripts\switch1\deploy-mtp.ps1 -NroPath .\build\switch\Moon-Stock.nro
#>
[CmdletBinding()]
param(
    [string]$NroPath = '',
    [string]$DeviceName = 'Switch',
    [string[]]$DestParts = @('Homebrew', 'Moon-Stock'),
    [string]$DestFileName = 'Moon-Stock.nro',
    [int]$TimeoutSec = 240
)

$ErrorActionPreference = 'Stop'

$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
if (-not $NroPath) {
    foreach ($candidate in @(
            (Join-Path $RepoRoot 'build\switch\Moon-Stock.nro'),
            (Join-Path $RepoRoot 'build\switch\Moonlight.nro'),
            (Join-Path ([Environment]::GetFolderPath('Desktop')) 'Moon-Stock.nro')
        )) {
        if (Test-Path -LiteralPath $candidate) {
            $NroPath = $candidate
            break
        }
    }
}
if (-not $NroPath -or -not (Test-Path -LiteralPath $NroPath)) {
    throw 'NRO not found. Pass -NroPath or build first.'
}

$NroPath = (Resolve-Path -LiteralPath $NroPath).Path
$sha = (Get-FileHash -LiteralPath $NroPath -Algorithm SHA256).Hash
$size = (Get-Item -LiteralPath $NroPath).Length
Write-Host "SRC  $NroPath"
Write-Host "     $([math]::Round($size / 1MB, 2)) MB"
Write-Host "     SHA256 $sha"

# Shell copy flags: silent + yes-to-all + no error UI + no confirm mkdir
$script:CopyFlags = 4 + 16 + 1024 + 512

function Get-MtpFolder {
    param(
        [Parameter(Mandatory)][object]$Shell,
        [Parameter(Mandatory)][string]$DeviceName,
        [Parameter(Mandatory)][string[]]$PathParts
    )
    $folder = $null
    foreach ($item in $Shell.NameSpace(17).Items()) {
        if ($item.Name -eq $DeviceName) {
            $folder = $item.GetFolder
            break
        }
    }
    if (-not $folder) {
        $names = @($Shell.NameSpace(17).Items() | ForEach-Object Name) -join ', '
        throw "MTP device '$DeviceName' not found (have: $names). Open DBI MTP first."
    }
    foreach ($part in $PathParts) {
        $next = $null
        foreach ($child in $folder.Items()) {
            if ($child.Name -eq $part) {
                $next = $child.GetFolder
                break
            }
        }
        if (-not $next) {
            $have = @($folder.Items() | ForEach-Object Name) -join ', '
            throw "Missing MTP folder '$part' (have: $have)"
        }
        $folder = $next
    }
    return $folder
}

function Get-MtpNames {
    param([Parameter(Mandatory)]$Folder)
    return @($Folder.Items() | ForEach-Object Name)
}

function Wait-MtpName {
    param(
        [Parameter(Mandatory)]$Folder,
        [Parameter(Mandatory)][string]$Name,
        [Parameter(Mandatory)][bool]$Present,
        [int]$TimeoutSec = 240
    )
    $deadline = (Get-Date).AddSeconds($TimeoutSec)
    do {
        $names = Get-MtpNames $Folder
        $has = $names -contains $Name
        if ($Present -and $has) { return $true }
        if (-not $Present -and -not $has) { return $true }
        Start-Sleep -Seconds 1
    } while ((Get-Date) -lt $deadline)
    return $false
}

function Move-MtpItemOffDevice {
    param(
        [Parameter(Mandatory)]$Shell,
        [Parameter(Mandatory)]$Folder,
        [Parameter(Mandatory)][string]$Name,
        [Parameter(Mandatory)][string]$ParkDir
    )
    $item = $null
    foreach ($child in $Folder.Items()) {
        if ($child.Name -eq $Name) {
            $item = $child
            break
        }
    }
    if (-not $item) { return $false }

    New-Item -ItemType Directory -Force -Path $ParkDir | Out-Null
    $parkNs = $Shell.NameSpace($ParkDir)
    if (-not $parkNs) { throw "Cannot open park folder: $ParkDir" }

    Write-Host "PARK $Name -> $ParkDir"
    # MoveHere with silent flags — no delete confirmation dialog.
    $parkNs.MoveHere($item, $script:CopyFlags)
    if (-not (Wait-MtpName -Folder $Folder -Name $Name -Present:$false -TimeoutSec 180)) {
        throw "Timed out parking '$Name' off device (check for a stuck Explorer dialog)."
    }
    return $true
}

$shell = New-Object -ComObject Shell.Application
$dest = Get-MtpFolder -Shell $shell -DeviceName $DeviceName -PathParts $DestParts

$work = Join-Path $env:TEMP ('mtp-moon-deploy-' + [guid]::NewGuid().ToString('n'))
$park = Join-Path $env:TEMP ('mtp-moon-park-' + [guid]::NewGuid().ToString('n'))
New-Item -ItemType Directory -Force -Path $work | Out-Null
New-Item -ItemType Directory -Force -Path $park | Out-Null

try {
    $stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
    $stageName = "Moon-Stock-$stamp.nro"
    $stagePath = Join-Path $work $stageName
    Copy-Item -LiteralPath $NroPath -Destination $stagePath -Force

    Write-Host "COPY $stageName (unique, no overwrite prompt)"
    $dest.CopyHere($stagePath, $script:CopyFlags)
    if (-not (Wait-MtpName -Folder $dest -Name $stageName -Present:$true -TimeoutSec $TimeoutSec)) {
        throw "Staged file '$stageName' did not appear on MTP."
    }

    # Free the canonical name without delete dialogs.
    [void](Move-MtpItemOffDevice -Shell $shell -Folder $dest -Name $DestFileName -ParkDir $park)

    $finalPath = Join-Path $work $DestFileName
    Copy-Item -LiteralPath $NroPath -Destination $finalPath -Force
    Write-Host "COPY $DestFileName"
    $dest.CopyHere($finalPath, $script:CopyFlags)
    if (-not (Wait-MtpName -Folder $dest -Name $DestFileName -Present:$true -TimeoutSec $TimeoutSec)) {
        throw "Final '$DestFileName' did not appear on MTP."
    }

    # Cleanup staged unique name the same silent way.
    [void](Move-MtpItemOffDevice -Shell $shell -Folder $dest -Name $stageName -ParkDir $park)

    Write-Host '=== MTP Moon-Stock ==='
    Get-MtpNames $dest | ForEach-Object { Write-Host "  $_" }
    Write-Host "OK   $DeviceName/$($DestParts -join '/')/$DestFileName"
    Write-Host "SHA  $sha"
}
finally {
    Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction SilentlyContinue
    # Keep park briefly in case MoveHere is still flushing; best-effort cleanup.
    Start-Sleep -Seconds 1
    Remove-Item -LiteralPath $park -Recurse -Force -ErrorAction SilentlyContinue
}
